# 11. Exercise: HTTPS collector with libcurl

**Goal:** Validate the HTTPS feed with your own certificate.

**Time:** [TLS checks](../index.md#timing) · time the build separately

**Requires:** [10. Exercise: generator, FIFO, parser and screen](10-fifo.md)

## Steps

The standalone image has no generator.
It fetches quotes from an HTTPS source and writes them to the same FIFO.
The same `quote-screen` reads them.

The source returns plain text, one `v1,...` line per quote.
The collector does not check the lines. `quote-screen` checks them.

Create the directory:

```bash
mkdir -p meta-przestaw/recipes-trading/quote-collector/files
```

Copy the header from [lesson 10](../03-product/10-fifo.md) after every edit, so both build systems see the same implementation. Work from the tutorial root (the directory containing `kas.yml`) in each host terminal. The server and its private key stay in `$HOME/quote-lab`. Only the public certificate goes into the standalone images.

```bash
files=meta-przestaw/recipes-trading/quote-collector/files
cp meta-przestaw/recipes-apps/udp-listener/files/fifo.hpp "$files/"
mkdir -p -m 700 "$HOME/quote-lab"
```

Issue a self-signed certificate once for the lab, not once per build. This block replaces the key and certificate:

```bash
files=meta-przestaw/recipes-trading/quote-collector/files
openssl req -x509 -newkey rsa:2048 -nodes -days 365 -subj /CN=localhost \
  -addext 'subjectAltName=DNS:localhost,IP:127.0.0.1,IP:10.0.2.2' \
  -keyout "$HOME/quote-lab/server.key" -out "$files/lab.pem"
```

Save this as `$HOME/quote-lab/feed.py`:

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

Check the dates and both IP addresses. If less than a day remains, stop the server, repeat the issuance block and restart it. Rebuild and reboot every standalone image you use (Yocto: chapters 12 and 16; Buildroot: [lesson 20](../05-release/20-buildroot.md), `quote-collector-dirclean` first). Compare `sha256sum "$files/lab.pem"` on the host with `sha256sum /etc/quote-lab.pem` in each guest. An old guest still trusts the old certificate.

Leave the server running. From another host terminal try the same request twice. The first must fail certificate verification, the second must return a fresh record. A refused connection does not count as a negative TLS test.

```bash
curl -fsS https://localhost:8443/quotes
curl -fsS --cacert meta-przestaw/recipes-trading/quote-collector/files/lab.pem https://localhost:8443/quotes
```

<!-- OUTPUT: curl -fsS https://localhost:8443/quotes; curl -fsS --cacert .../lab.pem https://localhost:8443/quotes -->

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

`CURLOPT_PROTOCOLS_STR` needs libcurl 7.85 or newer. Leave peer and hostname checks enabled. Only the lab collector trusts `lab.pem`. For a public service point `CA_FILE` at the distribution bundle instead. A failed transfer or non-200 response must never put a partial quote on the screen.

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

`DEPENDS = "curl"` puts the headers and CMake files of libcurl in the recipe sysroot.
The `RDEPENDS` list has no libcurl. BitBake adds the library package from the `NEEDED` entry of the binary.
`ca-certificates` and `trading-common` are data, not libraries, so they are listed by hand.
`inherit pkgconfig` is there because CMake's `FindCURL` module can call `pkg-config`.

Build the recipe and read its run-time dependencies:

```bash
kas shell kas.yml -c "bitbake quote-collector && oe-pkgdata-util read-value RDEPENDS quote-collector"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake quote-collector && oe-pkgdata-util read-value RDEPENDS quote-collector" -->

Look for the libcurl package, `ca-certificates` and `trading-common`.

Create the FIFO before opening the screen. Run this block in the first terminal.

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

Back in the first terminal, run one command at a time. The system trust store should reject the lab certificate. Stop the collector with Ctrl-C, then use your own certificate. Check that `forwarded` rises and `AAA` stays fresh.

```bash
./build-collector/quote-collector https://localhost:8443/quotes /etc/ssl/certs/ca-certificates.crt quotes.fifo
./build-collector/quote-collector https://localhost:8443/quotes "$files/lab.pem" quotes.fifo
```

<!-- OUTPUT: ./build-collector/quote-collector https://localhost:8443/quotes "$files/lab.pem" quotes.fifo -->

## Check

```bash
curl -fsS --cacert meta-przestaw/recipes-trading/quote-collector/files/lab.pem https://localhost:8443/quotes
```

With the server running, expect a fresh AAA record.

## Pitfalls

A mismatched SAN fails even with the right trust file. [Common errors](../05-release/21-errors.md).

---

[Previous](10-fifo.md) · [Module](index.md) · [Course map](../index.md) · [Next](12-images.md)
