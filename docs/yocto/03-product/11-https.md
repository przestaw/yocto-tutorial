# M3.02. Exercise: HTTPS collector with libcurl

In the standalone image we'll replace the generator and UDP receiver with a C++ collector. It uses libcurl to fetch quotes over HTTPS and writes them to the same FIFO.

The server returns plain text, one `v1,...` line per quote. Since the format hasn't changed, we can leave validation to `quote-screen`.

In each host terminal, work from the tutorial root, the directory containing `kas.yml`. Create the collector directory:

```bash
mkdir -p meta-przestaw/recipes-trading/quote-collector/files
```

Copy the header from [lesson M3.01](../03-product/10-fifo.md) and repeat the copy after each edit so both build systems see the same implementation. Keep the server and its private key in `$HOME/quote-lab`. Only the public certificate goes into the standalone images.

```bash
files=meta-przestaw/recipes-trading/quote-collector/files
cp meta-przestaw/recipes-apps/udp-listener/files/fifo.hpp "$files/"
mkdir -p -m 700 "$HOME/quote-lab"
```

Issue a self-signed certificate once for the lab, not once per build. It covers two ways to reach the same server: `127.0.0.1` on the host and `10.0.2.2` from the guest with QEMU's user-mode networking. Running this block again replaces the key and certificate:

```bash
files=meta-przestaw/recipes-trading/quote-collector/files
openssl req -x509 -newkey rsa:2048 -nodes -days 365 -subj /CN=localhost \
  -addext 'subjectAltName=DNS:localhost,IP:127.0.0.1,IP:10.0.2.2' \
  -keyout "$HOME/quote-lab/server.key" -out "$files/lab.pem"
```

Each request returns the same prices for `AAA` with a fresh timestamp. Save this as `$HOME/quote-lab/feed.py`:

The finished example is also in `tools/feed.py` at M3.

```python
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
import ssl
import time

class Feed(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path != "/quotes":
            self.send_error(404)
            return
        stamp = time.time_ns() // 1_000_000
        body = f"v1,AAA,100.01,100.03,{stamp}\n".encode("ascii")
        self.send_response(200)
        self.send_header("Content-Type", "text/plain")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

server = HTTPServer(("127.0.0.1", 8443), Feed)
ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
ctx.load_cert_chain("meta-przestaw/recipes-trading/quote-collector/files/lab.pem",
                    Path.home() / "quote-lab/server.key")
server.socket = ctx.wrap_socket(server.socket, server_side=True)
server.serve_forever()
```

Start the server on the host **from the tutorial root**, not from `$HOME/quote-lab`: `load_cert_chain` opens `lab.pem` relative to the working directory. Repeat this check and launch before each standalone guest test if the server is not already running.

```bash
files=meta-przestaw/recipes-trading/quote-collector/files
date -u
sha256sum "$files/lab.pem"
openssl x509 -in "$files/lab.pem" -noout -dates -ext subjectAltName -checkend 86400 &&
  python3 "$HOME/quote-lab/feed.py"
```

Check the validity dates and both IP addresses in the Subject Alternative Name (SAN) field. If less than a day remains, stop the server, issue a new certificate and restart the server.

Each old image still trusts the previous certificate, so rebuild and reboot every standalone image you use. For Yocto, follow M3.03 and M4.04. For Buildroot, run `quote-collector-dirclean` first (see [lesson M5.04](../05-release/20-buildroot.md)). Compare `sha256sum "$files/lab.pem"` on the host with `sha256sum /etc/quote-lab.pem` in each guest. The checksums should match.

Leave the server running. From another host terminal send the same request twice, first without specifying a certificate and then with the lab certificate:

```bash
curl -fsS https://localhost:8443/quotes
curl -fsS --cacert meta-przestaw/recipes-trading/quote-collector/files/lab.pem https://localhost:8443/quotes
```

<!-- OUTPUT: curl -fsS https://localhost:8443/quotes; curl -fsS --cacert .../lab.pem https://localhost:8443/quotes -->

The first request should fail certificate verification. A refused connection doesn't count: the client never reached verification. The second request should return a fresh `AAA` quote. If verification still fails, check the server address against the certificate's SAN.

## The C++ collector

A failed transfer can leave part of a quote in the buffer. We clear it before each request and write to the FIFO only after a successful transfer with HTTP status 200 and a trailing newline.

`meta-przestaw/recipes-trading/quote-collector/files/main.cpp`:

```cpp
#include "fifo.hpp"
#include <curl/curl.h>
#include <csignal>
#include <sstream>

std::size_t collect(char* data, std::size_t size, std::size_t count, void* context) {
    auto& body = *static_cast<std::string*>(context);
    auto n = size * count;
    if (n > 65536 - body.size()) return 0;
    try { body.append(data, n); }
    catch (...) { return 0; }
    return n;
}

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Usage: quote-collector URL CA_FILE FIFO\n";
        return 1;
    }
    std::signal(SIGPIPE, SIG_IGN);
    FifoSink sink{argv[3]};
    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) return 1;
    auto* curl = curl_easy_init();
    if (!curl) return 1;
    std::string body;
    if (curl_easy_setopt(curl, CURLOPT_URL, argv[1]) ||
        curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, "https") ||
        curl_easy_setopt(curl, CURLOPT_CAINFO, argv[2]) ||
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L) ||
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, collect) ||
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body)) {
        std::cerr << "cannot configure HTTPS request\n";
        return 1;
    }
    for (;;) {
        // A failed request may still have delivered a partial body.
        body.clear();
        auto rc = curl_easy_perform(curl);
        long status = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
        if (rc != CURLE_OK) std::cerr << curl_easy_strerror(rc) << '\n';
        else if (status != 200) std::cerr << "HTTP " << status << '\n';
        else if (!body.ends_with('\n')) std::cerr << "missing final LF\n";
        else {
            std::istringstream records(body);
            for (std::string line; std::getline(records, line); ) sink.write_line(line);
        }
        ::sleep(5);
    }
}
```

We restrict transfers to HTTPS with `CURLOPT_PROTOCOLS_STR`, which requires libcurl 7.85 or newer. Leave peer and hostname checks enabled. Trust `lab.pem` only in the lab. For a public service, point `CA_FILE` at the distribution's certificate bundle instead.

`meta-przestaw/recipes-trading/quote-collector/files/CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.16)
project(quote-collector VERSION 1.0 LANGUAGES CXX)

include(GNUInstallDirs)

find_package(CURL REQUIRED)

add_executable(quote-collector main.cpp)
target_compile_features(quote-collector PRIVATE cxx_std_20)
target_compile_options(quote-collector PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(quote-collector PRIVATE CURL::libcurl)

install(TARGETS quote-collector RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
```

`meta-przestaw/recipes-trading/quote-collector/files/quote-collector.default`:

```sh
QUOTE_URL=https://10.0.2.2:8443/quotes
CA_FILE=/etc/quote-lab.pem
```

`meta-przestaw/recipes-trading/quote-collector/files/quote-collector.service`:

```ini
[Unit]
Description=HTTPS quote collector
After=network-online.target
Wants=network-online.target

[Service]
EnvironmentFile=/etc/default/quote-collector
DynamicUser=yes
SupplementaryGroups=trading
ReadWritePaths=/run/trading
ExecStart=/usr/bin/quote-collector ${QUOTE_URL} ${CA_FILE} /run/trading/quotes.fifo
Restart=on-failure
RestartSec=5

[Install]
WantedBy=multi-user.target
```

`meta-przestaw/recipes-trading/quote-collector/quote-collector_1.0.bb`:

```bitbake
SUMMARY = "HTTPS quote collector (C++20, libcurl)"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
    file://CMakeLists.txt \
    file://fifo.hpp file://lab.pem file://main.cpp \
    file://quote-collector.service \
    file://quote-collector.default \
"
S = "${UNPACKDIR}"

inherit cmake pkgconfig systemd

DEPENDS = "curl"

SYSTEMD_SERVICE:${PN} = "quote-collector.service"

do_install:append() {
    install -d ${D}${systemd_system_unitdir} ${D}${sysconfdir}/default
    install -m 0644 ${UNPACKDIR}/lab.pem ${D}${sysconfdir}/quote-lab.pem
    install -m 0644 ${UNPACKDIR}/quote-collector.service ${D}${systemd_system_unitdir}/
    install -m 0644 ${UNPACKDIR}/quote-collector.default ${D}${sysconfdir}/default/quote-collector
}

RDEPENDS:${PN} = "ca-certificates trading-common"
```

To build the collector we need libcurl's headers and CMake files. `DEPENDS = "curl"` puts them in the recipe sysroot. We also use `inherit pkgconfig` because CMake's `FindCURL` module can call `pkg-config`.

At run time we need the library itself. We leave it out of `RDEPENDS` because BitBake reads the binary's `NEEDED` entry and adds the library package automatically. That won't catch data or configuration dependencies, so we list `ca-certificates` and `trading-common` explicitly.

Build the recipe and read its run-time dependencies:

```bash
kas shell kas.yml -c "bitbake quote-collector && oe-pkgdata-util read-value RDEPENDS quote-collector"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake quote-collector && oe-pkgdata-util read-value RDEPENDS quote-collector" -->

Look for the libcurl package, `ca-certificates` and `trading-common`.

## Run the collector on the host

Leave the server running and open two more terminals. In the first, build the collector and create the FIFO before starting the screen:

```bash
files=meta-przestaw/recipes-trading/quote-collector/files
cmake -S "$files" -B build-collector
cmake --build build-collector
test -p quotes.fifo || mkfifo quotes.fifo
```

In a second terminal, start the reader:

```bash
python3 meta-przestaw/recipes-trading/quote-screen/files/quote-screen.py --input quotes.fifo
```

Back in the first terminal, run only the first command. The collector uses the system trust store, so it should reject the lab certificate. Stop it with Ctrl-C, then run the second command to use your own certificate:

```bash
./build-collector/quote-collector https://localhost:8443/quotes /etc/ssl/certs/ca-certificates.crt quotes.fifo
./build-collector/quote-collector https://localhost:8443/quotes "$files/lab.pem" quotes.fifo
```

<!-- OUTPUT: ./build-collector/quote-collector https://localhost:8443/quotes "$files/lab.pem" quotes.fifo -->

If `forwarded` increases and the age of `AAA` keeps dropping back down, the same screen is now receiving quotes over HTTPS. Next we'll build a separate image for each feed.

---

[Previous](10-fifo.md) · [Module](index.md) · [Course map](../index.md) · [Next](12-images.md)
