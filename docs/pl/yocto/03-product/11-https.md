# 11. Ćwiczenie: kolektor HTTPS z libcurl

**Cel:** Zweryfikujesz źródło HTTPS własnym certyfikatem.

**Czas:** [próby TLS](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [10. Ćwiczenie: generator, FIFO, parser i ekran](10-fifo.md)

## Kroki

Obraz samodzielny nie ma generatora.
Pobiera notowania ze źródła HTTPS i zapisuje je do tego samego FIFO.
Czyta je ten sam `quote-screen`.

Źródło zwraca zwykły tekst, jedną linię `v1,...` na notowanie.
Kolektor nie sprawdza linii. Sprawdza je `quote-screen`.

Utwórz katalog:

```bash
mkdir -p meta-przestaw/recipes-trading/quote-collector/files
```

Po każdej zmianie kopiuj nagłówek z [lekcji 10](../03-product/10-fifo.md), żeby oba systemy budowania widziały tę samą implementację. W każdym terminalu hosta pracuj z katalogu głównego kursu (tego z `kas.yml`). Serwer i klucz prywatny zostają w `$HOME/quote-lab`. Do obrazów standalone trafia tylko certyfikat publiczny.

```bash
files=meta-przestaw/recipes-trading/quote-collector/files
cp meta-przestaw/recipes-apps/udp-listener/files/fifo.hpp "$files/"
mkdir -p -m 700 "$HOME/quote-lab"
```

Certyfikat z podpisem własnym wystaw raz na potrzeby ćwiczeń, a nie przy każdej budowie obrazu. Ten blok zastępuje klucz i certyfikat:

```bash
files=meta-przestaw/recipes-trading/quote-collector/files
openssl req -x509 -newkey rsa:2048 -nodes -days 365 -subj /CN=localhost \
  -addext 'subjectAltName=DNS:localhost,IP:127.0.0.1,IP:10.0.2.2' \
  -keyout "$HOME/quote-lab/server.key" -out "$files/lab.pem"
```

Zapisz ten kod jako `$HOME/quote-lab/feed.py`:

Gotowy przykład znajdziesz też w `tools/feed.py` w M3.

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

Uruchom serwer na hoście **z katalogu głównego kursu**, nie z `$HOME/quote-lab`: `load_cert_chain` szuka `lab.pem` względem katalogu roboczego. Jeśli serwer nie działa, przed każdą próbą z gościem standalone powtórz sprawdzenie i uruchomienie:

```bash
files=meta-przestaw/recipes-trading/quote-collector/files
date -u
sha256sum "$files/lab.pem"
openssl x509 -in "$files/lab.pem" -noout -dates -ext subjectAltName -checkend 86400 &&
  python3 "$HOME/quote-lab/feed.py"
```

Sprawdź daty i oba adresy IP. Jeśli do wygaśnięcia została mniej niż doba, zatrzymaj serwer, powtórz blok wystawiania certyfikatu i uruchom serwer ponownie. Przebuduj i uruchom każdy używany obraz standalone (Yocto: rozdziały 12 i 16; Buildroot: [lekcja 20](../05-release/20-buildroot.md), najpierw `quote-collector-dirclean`). Porównaj `sha256sum "$files/lab.pem"` na hoście z `sha256sum /etc/quote-lab.pem` w każdym gościu. Stary obraz wciąż ufa poprzedniemu certyfikatowi.

Zostaw serwer włączony. W drugim terminalu hosta wyślij dwukrotnie to samo żądanie. Pierwsze ma się nie udać z powodu weryfikacji certyfikatu, drugie ma zwrócić świeży rekord. Odmowa połączenia nie zalicza negatywnej próby TLS.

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
        // Po błędzie w buforze może zostać część odpowiedzi.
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

`CURLOPT_PROTOCOLS_STR` wymaga libcurl od wersji 7.85. Zostaw włączoną kontrolę certyfikatu i nazwy hosta. Tylko testowy kolektor ufa `lab.pem`. Dla usługi publicznej wskaż w `CA_FILE` pakiet certyfikatów dystrybucji. Po błędzie transferu lub odpowiedzi innej niż 200 na ekran nie może trafić fragment notowania.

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

`DEPENDS = "curl"` umieszcza nagłówki i pliki CMake biblioteki libcurl w sysroocie receptury.
Lista `RDEPENDS` nie zawiera libcurl. BitBake dodaje pakiet biblioteki na podstawie wpisu `NEEDED` w programie.
`ca-certificates` i `trading-common` to dane, a nie biblioteki, więc są wpisane ręcznie.
`inherit pkgconfig` jest tu dlatego, że moduł CMake `FindCURL` może wywołać `pkg-config`.

Zbuduj recepturę i odczytaj jej zależności czasu działania:

```bash
kas shell kas.yml -c "bitbake quote-collector && oe-pkgdata-util read-value RDEPENDS quote-collector"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake quote-collector && oe-pkgdata-util read-value RDEPENDS quote-collector" -->

Odszukaj pakiet libcurl, `ca-certificates` i `trading-common`.

Utwórz potok przed uruchomieniem ekranu. W pierwszym terminalu wykonaj:

```bash
files=meta-przestaw/recipes-trading/quote-collector/files
cmake -S "$files" -B build-collector
cmake --build build-collector
test -p quotes.fifo || mkfifo quotes.fifo
```

W drugim terminalu uruchom czytnik:

```bash
python3 meta-przestaw/recipes-trading/quote-screen/files/quote-screen.py --input quotes.fifo
```

Wróć do pierwszego terminala. Uruchom najpierw tylko pierwsze polecenie. Systemowy magazyn zaufania powinien odrzucić certyfikat z laboratorium. Zatrzymaj kolektor przez Ctrl-C i uruchom drugie polecenie z własnym certyfikatem. Sprawdź, czy rośnie `forwarded`, a oferta `AAA` pozostaje świeża.

```bash
./build-collector/quote-collector https://localhost:8443/quotes /etc/ssl/certs/ca-certificates.crt quotes.fifo
./build-collector/quote-collector https://localhost:8443/quotes "$files/lab.pem" quotes.fifo
```

<!-- OUTPUT: ./build-collector/quote-collector https://localhost:8443/quotes "$files/lab.pem" quotes.fifo -->

## Sprawdzenie

```bash
curl -fsS --cacert meta-przestaw/recipes-trading/quote-collector/files/lab.pem https://localhost:8443/quotes
```

Przy działającym serwerze oczekuj świeżej oferty AAA.

## Pułapki

Niezgodny SAN spowoduje błąd mimo poprawnego certyfikatu zaufania. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](10-fifo.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](12-images.md)
