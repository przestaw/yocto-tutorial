# M3.02. Ćwiczenie: kolektor HTTPS z libcurl

W drugim, samodzielnym wariancie obrazu generator i odbiornik UDP zastąpimy kolektorem napisanym w C++. Za pomocą libcurl kolektor pobierze notowania przez HTTPS i zapisze je do tego samego FIFO.

Serwer zwróci zwykły tekst, po jednej linii `v1,...` na notowanie. Format się nie zmienia, więc sprawdzanie treści notowań nadal zostawimy programowi `quote-screen`.

W każdym terminalu hosta pracuj w katalogu głównym kursu, czyli tam, gdzie jest `kas.yml`. Utwórz katalog na pliki kolektora:

```bash
mkdir -p meta-przestaw/recipes-trading/quote-collector/files
```

Skopiuj nagłówek z [lekcji M3.01](../03-product/10-fifo.md). Powtarzaj to po każdej zmianie nagłówka, żeby oba systemy budowania korzystały z tej samej implementacji. Przygotuj też osobny katalog `$HOME/quote-lab` na serwer i jego klucz prywatny. Do obrazów standalone trafi tylko certyfikat publiczny.

```bash
files=meta-przestaw/recipes-trading/quote-collector/files
cp meta-przestaw/recipes-apps/udp-listener/files/fifo.hpp "$files/"
mkdir -p -m 700 "$HOME/quote-lab"
```

Na potrzeby ćwiczeń wystaw certyfikat z podpisem własnym. Zrób to raz, bo każde wykonanie poniższego polecenia zastępuje zarówno klucz, jak i certyfikat:

```bash
files=meta-przestaw/recipes-trading/quote-collector/files
openssl req -x509 -newkey rsa:2048 -nodes -days 365 -subj /CN=localhost \
  -addext 'subjectAltName=DNS:localhost,IP:127.0.0.1,IP:10.0.2.2' \
  -keyout "$HOME/quote-lab/server.key" -out "$files/lab.pem"
```

Na każde żądanie notowań serwer zwróci te same ceny dla AAA, ale z aktualnym znacznikiem czasu. Zapisz poniższy kod jako `$HOME/quote-lab/feed.py`. W gotowej wersji M3 znajdziesz go też w `tools/feed.py`.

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

Sprawdź certyfikat i uruchom serwer na hoście **z katalogu głównego kursu**, nie z `$HOME/quote-lab`. Funkcja `load_cert_chain` szuka `lab.pem` względem katalogu roboczego. Przed każdą próbą z obrazem samodzielnym powtórz poniższe kroki, jeśli serwer nie jest już uruchomiony:

```bash
files=meta-przestaw/recipes-trading/quote-collector/files
date -u
sha256sum "$files/lab.pem"
openssl x509 -in "$files/lab.pem" -noout -dates -ext subjectAltName -checkend 86400 &&
  python3 "$HOME/quote-lab/feed.py"
```

Sprawdź okres ważności certyfikatu oraz oba adresy IP w polu SAN (Subject Alternative Name). Jeśli do wygaśnięcia została mniej niż doba, zatrzymaj serwer, wystaw nowy certyfikat i uruchom serwer ponownie.

Po wymianie certyfikatu przebuduj i uruchom każdy używany obraz samodzielny, bo stary obraz wciąż ufa poprzedniemu certyfikatowi. W Yocto skorzystaj z lekcji M3.03 i M4.04. W Buildroot zacznij od `quote-collector-dirclean` (zob. [lekcja M5.04](../05-release/20-buildroot.md)). Porównaj sumy kontrolne z `sha256sum "$files/lab.pem"` na hoście i `sha256sum /etc/quote-lab.pem` w każdym systemie gościa. Powinny być identyczne.

Zostaw serwer włączony. W drugim terminalu hosta wyślij to samo żądanie najpierw bez wskazania certyfikatu, a potem z certyfikatem z ćwiczenia:

```bash
curl -fsS https://localhost:8443/quotes
curl -fsS --cacert meta-przestaw/recipes-trading/quote-collector/files/lab.pem https://localhost:8443/quotes
```

<!-- OUTPUT: curl -fsS https://localhost:8443/quotes; curl -fsS --cacert .../lab.pem https://localhost:8443/quotes -->

Pierwsza próba powinna zakończyć się błędem weryfikacji certyfikatu. Odmowa połączenia to inny błąd: klient nie dotarł jeszcze do weryfikacji. Za drugim razem powinno przyjść aktualne notowanie `AAA`. Jeśli klient nadal odrzuca certyfikat, porównaj adres serwera z polem SAN.

## Kolektor w C++

Po błędzie pobierania w buforze może zostać fragment notowania. Dlatego przed każdym żądaniem czyścimy bufor, a do FIFO piszemy dopiero po udanym transferze, jeśli serwer zwrócił kod 200 i odpowiedź kończy się znakiem nowej linii.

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

Opcją `CURLOPT_PROTOCOLS_STR` ograniczamy protokół do HTTPS. Wymaga to libcurl w wersji 7.85 lub nowszej. Zostaw włączoną weryfikację certyfikatu i nazwy hosta. Tylko w ćwiczeniu kolektor ma ufać `lab.pem`. Dla usługi publicznej wskaż w `CA_FILE` zestaw certyfikatów dystrybucji.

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

Do zbudowania kolektora potrzebujemy nagłówków i plików CMake biblioteki libcurl. Dzięki `DEPENDS = "curl"` trafią do sysroota receptury. Dodajemy też `inherit pkgconfig`, bo moduł CMake `FindCURL` może wywołać `pkg-config`.

Do uruchomienia kolektora potrzebna jest sama biblioteka. Nie wpisujemy jej do `RDEPENDS`, bo BitBake odczyta wpis `NEEDED` w pliku wykonywalnym i sam doda odpowiedni pakiet. W ten sposób nie wykryje zależności od danych i konfiguracji, więc `ca-certificates` i `trading-common` dopisujemy ręcznie.

Zbuduj kolektor i sprawdź, jakich pakietów potrzebuje do działania:

```bash
kas shell kas.yml -c "bitbake quote-collector && oe-pkgdata-util read-value RDEPENDS quote-collector"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake quote-collector && oe-pkgdata-util read-value RDEPENDS quote-collector" -->

Na liście obok `ca-certificates` i `trading-common` powinien pojawić się pakiet libcurl.

## Próba na hoście

Serwer nadal działa w osobnym terminalu. Do próby potrzebujesz dwóch kolejnych. W pierwszym zbuduj kolektor i przygotuj potok, zanim uruchomisz ekran:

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

Wróć do terminala, w którym powstał kolektor. Wykonaj najpierw tylko pierwsze polecenie. Kolektor korzysta w nim z systemowego zestawu certyfikatów, więc powinien odrzucić certyfikat serwera. Zatrzymaj kolektor przez Ctrl-C i wykonaj drugie polecenie, tym razem z własnym certyfikatem:

```bash
./build-collector/quote-collector https://localhost:8443/quotes /etc/ssl/certs/ca-certificates.crt quotes.fifo
./build-collector/quote-collector https://localhost:8443/quotes "$files/lab.pem" quotes.fifo
```

<!-- OUTPUT: ./build-collector/quote-collector https://localhost:8443/quotes "$files/lab.pem" quotes.fifo -->

Jeśli `forwarded` rośnie, a wiek oferty `AAA` regularnie spada, ten sam ekran odbiera już notowania przez HTTPS. W następnej lekcji zbudujemy osobny obraz dla każdego źródła.

---

[Poprzednia](10-fifo.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](12-images.md)
