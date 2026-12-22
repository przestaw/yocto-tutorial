# M3.01. Ćwiczenie: generator, FIFO, parser i ekran

Dotąd `udp-listener` zapisywał datagramy tylko do dziennika. Teraz wygenerujemy testowe notowania, a odbiornik przekaże je przez nazwany potok (FIFO) do programu, który wyświetli je w tabeli.

Zacznij od nowej gałęzi na podstawie M2. Jeśli korzystasz z gotowego M3, przed pierwszym poleceniem BitBake wystaw certyfikat z [lekcji M3.02](11-https.md). W M3 jest już receptura kolektora HTTPS. BitBake sprawdza, czy ma ona wszystkie pliki, nawet gdy budujesz tylko generator UDP.

```bash
git switch -c lab-m3 m2-service
```

W odbiorniku zachowamy dotychczasowe gniazdo i opcje wiersza poleceń. Dodamy tylko możliwość zapisu do potoku.

| Część | Język | Rola |
| --- | --- | --- |
| `trading-common` | konfiguracja | grupa `trading` i FIFO `/run/trading/quotes.fifo` |
| `quote-generator` | Python | losuje ceny i wysyła notowania do grupy multicastowej przez UDP |
| zmiana w `udp-listener` | C++20 | zapisuje treść datagramu jako jedną linię w FIFO |
| `quote-screen` | Python | czyta FIFO, sprawdza każdą linię i rysuje tabelę |

Utwórz katalogi:

```bash
mkdir -p meta-przestaw/recipes-trading/{trading-common,quote-generator,quote-screen}/files
```

## 1. `trading-common`: grupa i FIFO

Katalog `/run` znajduje się w systemie plików `tmpfs`, więc jego zawartość nie przetrwa ponownego uruchomienia systemu. Dlatego zlecimy systemd-tmpfiles tworzenie katalogu i potoku przy każdym rozruchu:

`meta-przestaw/recipes-trading/trading-common/files/trading.conf`:

```text
d /run/trading 0750 root trading -
p /run/trading/quotes.fifo 0660 root trading -
```

`meta-przestaw/recipes-trading/trading-common/trading-common_1.0.bb`:

```bitbake
SUMMARY = "Shared group and FIFO for the trading screen"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = "file://trading.conf"
S = "${UNPACKDIR}"

inherit allarch useradd

USERADD_PACKAGES = "${PN}"
GROUPADD_PARAM:${PN} = "--system trading"

do_install() {
    install -d ${D}${nonarch_libdir}/tmpfiles.d
    install -m 0644 ${UNPACKDIR}/trading.conf ${D}${nonarch_libdir}/tmpfiles.d/trading.conf
}

FILES:${PN} += "${nonarch_libdir}/tmpfiles.d"
```

Pakiet zawiera tylko konfigurację, więc nie zależy od architektury procesora. Zaznaczamy to klasą `allarch`. Ponowne użycie pakietu na innej maszynie wymaga jeszcze zgodnych sygnatur zadań.

## 2. `quote-generator`

Generator co sekundę losuje zmianę ceny i spread dla każdego symbolu. Każde notowanie wysyła w osobnym datagramie:

`meta-przestaw/recipes-trading/quote-generator/files/quote-generator.py`:

```python
#!/usr/bin/python3
"""Generator testowy. Wysyła rekordy v1,SYMBOL,BID,ASK,UNIX_MS przez multicast UDP."""
import argparse
import random
import socket
import time

def main() -> int:
    parser = argparse.ArgumentParser(description="Send test quotes over UDP multicast")
    parser.add_argument("--group", default="239.255.0.1")
    parser.add_argument("--port", type=int, default=5000)
    parser.add_argument("--interval", type=float, default=1.0, help="seconds between rounds")
    parser.add_argument("--symbols", default="AAA,BBB,CCC")
    args = parser.parse_args()

    prices = {symbol: 100.0 for symbol in args.symbols.split(",") if symbol}
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM, socket.IPPROTO_UDP)
    sock.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_TTL, 1)
    # Nadajnik i odbiornik działają w tej samej maszynie wirtualnej.
    sock.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_LOOP, 1)

    while True:
        for symbol in prices:
            mid = max(1.0, prices[symbol] + random.uniform(-0.5, 0.5))
            prices[symbol] = mid
            spread = random.uniform(0.01, 0.10)
            line = (
                f"v1,{symbol},{mid - spread / 2:.2f},{mid + spread / 2:.2f},"
                f"{int(time.time() * 1000)}"
            )
            sock.sendto(line.encode("ascii"), (args.group, args.port))
        time.sleep(args.interval)

if __name__ == "__main__":
    raise SystemExit(main())
```

Dzięki `IP_MULTICAST_LOOP` odbiornik na tym samym hoście dostaje kopię datagramu. Datagram trafia też do sieci, ale ustawienie `IP_MULTICAST_TTL` (time to live) na 1 ogranicza jego zasięg do sieci lokalnej.

`meta-przestaw/recipes-trading/quote-generator/files/quote-generator.service`:

```ini
[Unit]
Description=Offline test quote generator
After=network-online.target
Wants=network-online.target

[Service]
DynamicUser=yes
ExecStart=/usr/bin/quote-generator --group 239.255.0.1 --port 5000
Restart=on-failure
RestartSec=2

[Install]
WantedBy=multi-user.target
```

`meta-przestaw/recipes-trading/quote-generator/quote-generator_1.0.bb`:

```bitbake
SUMMARY = "Offline test quote generator (UDP multicast)"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
    file://quote-generator.py \
    file://quote-generator.service \
"
S = "${UNPACKDIR}"

inherit allarch systemd

SYSTEMD_SERVICE:${PN} = "quote-generator.service"

do_install() {
    install -d ${D}${bindir} ${D}${systemd_system_unitdir}
    install -m 0755 ${UNPACKDIR}/quote-generator.py ${D}${bindir}/quote-generator
    install -m 0644 ${UNPACKDIR}/quote-generator.service ${D}${systemd_system_unitdir}/
}

RDEPENDS:${PN} = "python3-core python3-io python3-math"
```

Skąd trzy pakiety Pythona w zależnościach generatora? W wydaniu Wrynose `socket.py` i `_socket` należą do `python3-io`, a `random.py` do `python3-math`. Samo rozszerzenie `math` znajdziesz jednak w `python3-core`, razem z `select` i `argparse`. Porównaj podział opisany w `layers/openembedded-core/meta/recipes-devtools/python/python3/python3-manifest.json` z nazwami pakietów, które wypisze poniższe polecenie:

```bash
kas shell kas.yml -c 'bitbake python3 &&
  for module in socket.py random.py lib-dynload/math.\*.so; do
    oe-pkgdata-util find-path "/usr/lib*/python3*/$module"
  done'
```

## 3. Wyjście do FIFO w `udp-listener`

Brak czytnika nie powinien wstrzymywać odbioru datagramów. Dlatego otworzymy FIFO z flagą `O_NONBLOCK`. W trzech sytuacjach pominiemy linię zamiast czekać:

- Nikt nie otworzył potoku do odczytu, więc `open()` kończy się błędem `ENXIO`.
- Potok jest pełny, więc `write()` kończy się błędem `EAGAIN`.
- Czytnik zamknął potok między otwarciem a zapisem, więc `write()` kończy się błędem `EPIPE`.

Zapis do `PIPE_BUF` bajtów jest atomowy. Zmieścimy w tym limicie całą linię razem ze znakiem końca wiersza, żeby notowania się nie mieszały.

Licznik `dropped` pokaże, ile rekordów nie trafiło do potoku, a `forwarded` policzy wszystkie linie zapisane w całości. Dopiero ekran sprawdzi ceny, więc notowanie z błędną ceną może zwiększyć zarówno `forwarded` w dzienniku, jak i `rejected` na ekranie.

Zmień pliki w `meta-przestaw/recipes-apps/udp-listener/files/`. Najpierw dodaj nagłówki do `main.cpp`:

```cpp
#include <fcntl.h>

#include <climits>
#include <optional>
#include <utility>
```

Dodaj ścieżkę wyjścia do `Config`:

```cpp
struct Config {
    std::string group = "239.255.0.1";
    std::uint16_t port = 5000;
    std::string output;  // pusta ścieżka wyłącza zapis do FIFO
};
```

Dodaj opcję do `parse_args()`, przed gałęzią `--help`:

```cpp
        } else if (arg == "--output" && i + 1 < argc) {
            cfg.output = argv[++i];
```

Zmień linię z opisem użycia:

```cpp
            std::cout << "Usage: udp-listener [--group IP] [--port PORT] [--output FIFO]\n";
```

W następnej lekcji do tego samego potoku będzie pisał kolektor HTTPS. Żeby oba programy C++ mogły korzystać z tego samego kodu, zapisz `fifo.hpp` obok `main.cpp` odbiornika i dopisz `file://fifo.hpp` do `SRC_URI` receptury.

Dla każdej linii otwieramy potok i zamykamy go po próbie zapisu. Wymaga to dodatkowych wywołań systemowych, ale po rozłączeniu czytnika nie zostaje nam otwarty deskryptor.

```cpp
#pragma once
#include <cerrno>
#include <climits>
#include <cstdio>
#include <fcntl.h>
#include <iostream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

struct FifoSink {
    std::string path;
    unsigned long forwarded = 0, dropped = 0;

    void write_line(std::string line) {
        bool sent = false;
        // Limit zapisu atomowego obejmuje też znak końca wiersza.
        if (line.size() < PIPE_BUF && line.find_first_of("\r\n") == std::string::npos) {
            line += '\n';
            int fd = ::open(path.c_str(), O_WRONLY | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW);
            if (fd >= 0) {
                struct stat st{};
                if (::fstat(fd, &st) == 0 && S_ISFIFO(st.st_mode)) {
                    auto n = ::write(fd, line.data(), line.size());
                    sent = n == static_cast<ssize_t>(line.size());
                    if (n < 0 && errno != EAGAIN && errno != EPIPE) std::perror("write");
                } else {
                    std::cerr << "expected FIFO: " << path << '\n';
                }
                ::close(fd);
            } else if (errno != ENXIO) {
                std::perror(path.c_str());
            }
        }
        if (sent) ++forwarded;
        else ++dropped;
        std::cout << "forwarded=" << forwarded << " dropped=" << dropped << std::endl;
    }
};
```

W `main.cpp` dodaj `#include "fifo.hpp"`.

W `main()`, po dwóch wywołaniach `sigaction()`, zignoruj `SIGPIPE`. Inaczej próba zapisu po odłączeniu czytnika zakończy proces, zanim obsłużymy `EPIPE`:

```cpp
    ::signal(SIGPIPE, SIG_IGN);
```

Przed pętlą odbioru utwórz obiekt wyjścia:

```cpp
    std::optional<FifoSink> sink;
    if (!cfg.output.empty()) {
        sink.emplace(FifoSink{cfg.output});
    }
```

W `main.cpp` zastąp całą pętlę `while`. Zachowaj deklarację `buf` przed pętlą i wywołanie z `IP_DROP_MEMBERSHIP` po niej.

W Linuksie `recvfrom()` z flagą `MSG_TRUNC` zwraca pełną długość datagramu, nawet jeśli nie zmieścił się w `buf`. Przed odczytem z bufora sprawdź więc najpierw, czy wywołanie się powiodło, a potem porównaj tę długość z rozmiarem bufora.

```cpp
    while (g_running.load()) {
        sockaddr_in sender{};
        socklen_t sender_len = sizeof(sender);
        ssize_t n = ::recvfrom(
            fd, buf.data(), buf.size(), MSG_TRUNC,
            reinterpret_cast<sockaddr*>(&sender), &sender_len);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            std::cerr << "recvfrom() failed: " << std::strerror(errno) << '\n';
            break;
        }
        const auto size = static_cast<std::size_t>(n);
        if (size > buf.size()) {
            std::cerr << "oversized datagram\n";
            continue;
        }

        const std::string payload = sanitize_payload(buf.data(), size);
        char addr_str[INET_ADDRSTRLEN]{};
        ::inet_ntop(AF_INET, &sender.sin_addr, addr_str, sizeof(addr_str));
        std::cout << "from=" << addr_str << ':' << ntohs(sender.sin_port)
                  << " bytes=" << n
                  << " payload=\"" << payload << '\"' << std::endl;
        if (sink) {
            sink->write_line(std::string(buf.data(), size));
        }
    }
```

Datagram o długości 2048 bajtów mieści się w buforze. Przy 2049 bajtach odbiornik wypisze `oversized datagram` i nic nie zapisze do FIFO.

Zwróć uwagę, że bajty sterujące zastępujemy kropkami tylko w dzienniku. Gdybyśmy tak samo zmienili dane przed zapisem do FIFO, parser mógłby uznać kropkę za separator dziesiętny i przyjąć błędną cenę.

W `udp-listener.service` zmień `ExecStart=` i dodaj grupę:

```ini
[Service]
Type=simple
User=udp-listener
Group=udp-listener
SupplementaryGroups=trading
ExecStart=/usr/bin/udp-listener --group 239.255.0.1 --port 5000 --output /run/trading/quotes.fifo
Restart=on-failure
RestartSec=2
```

Dopisz w `udp-listener_1.0.bb` zależność potrzebną w czasie działania:

```bitbake
RDEPENDS:${PN} += "trading-common"
```

## 4. `quote-screen`: parser i ekran

Ekran ma pokazywać wiek ofert nawet wtedy, gdy przestają napływać notowania. Dlatego co pół sekundy próbujemy odczytać dane bez blokowania i odświeżamy tabelę.

Gdy potok jest pusty i nikt nie ma go otwartego do zapisu, odczyt od razu zwraca koniec danych (EOF). Zostawiamy potok otwarty do odczytu, żeby po ponownym uruchomieniu nadawcy ekran znów odbierał notowania.

Zostaw `quotes.py` z pierwszego ćwiczenia i zapisz obok niego poniższy plik:

`meta-przestaw/recipes-trading/quote-screen/files/quote-screen.py`:

```python
#!/usr/bin/python3
import argparse
import os
import stat
import time
from quotes import now_ms, parse

def draw(quotes, rejected):
    print("\033[2J\033[H SYMBOL      BID      ASK    SPREAD    AGE(s)")
    now = now_ms()
    for symbol, (bid, ask, stamp) in sorted(quotes.items()):
        age = (now - stamp) / 1000
        state = "" if 0 <= age <= 15 else "STALE"
        print(f" {symbol:<6} {bid:8.2f} {ask:8.2f} {ask-bid:9.2f} {age:9.1f} {state}")
    print(f"rejected={rejected}", flush=True)

def run(path):
    fd = os.open(path, os.O_RDONLY | os.O_NONBLOCK | os.O_NOFOLLOW)
    if not stat.S_ISFIFO(os.fstat(fd).st_mode):
        raise ValueError("expected FIFO")
    quotes, pending, rejected = {}, b"", 0
    while True:
        try:
            pending += os.read(fd, 65536)
        except BlockingIOError:
            pass
        *lines, pending = pending.split(b"\n")
        for line in lines:
            q = parse(line.decode("ascii", errors="replace"), now_ms())
            if q is None:
                rejected += 1
                continue
            symbol, bid, ask, stamp = q
            # Odrzuć spóźnione duplikaty, zanim zastąpią cenę na ekranie.
            if symbol in quotes and stamp <= quotes[symbol][2]:
                rejected += 1
                continue
            quotes[symbol] = bid, ask, stamp
        draw(quotes, rejected)
        time.sleep(0.5)

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", default="/run/trading/quotes.fifo")
    try:
        run(parser.parse_args().input)
    except KeyboardInterrupt:
        pass
```

Zainstaluj oba pliki w prywatnym katalogu programu. Skrypt startowy wywoła interpreter z obrazu, a modułu nie trzeba dodawać do globalnej ścieżki Pythona.

`meta-przestaw/recipes-trading/quote-screen/quote-screen_1.0.bb`:

```bitbake
SUMMARY = "Terminal screen for trading quotes"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = "file://quote-screen.py file://quotes.py"
S = "${UNPACKDIR}"

inherit allarch

do_install() {
    install -d ${D}${bindir} ${D}${datadir}/quote-screen
    install -m 0644 ${UNPACKDIR}/*.py ${D}${datadir}/quote-screen/
    printf '%s\n' '#!/bin/sh' 'exec /usr/bin/python3 /usr/share/quote-screen/quote-screen.py "$@"' > ${D}${bindir}/quote-screen
    chmod 0755 ${D}${bindir}/quote-screen
}

RDEPENDS:${PN} = "python3-core trading-common"
```

Program `quote-screen` uruchomisz ręcznie po zalogowaniu, więc nie potrzebuje unitu systemd.

## 5. Test na hoście przed buildem

Najpierw sprawdź parser. Powinien przyjąć notowanie sprzed dokładnie 15 sekund i odrzucić wszystkie rekordy z pętli, w tym starszy o milisekundę. Jeśli tak się stanie, Python zakończy pracę bez komunikatu:

```bash
cd meta-przestaw/recipes-trading/quote-screen/files
python3 - <<'PY'
from quotes import parse
assert parse("v1,AAA,1,2,5000", 20000)
for record in ("v2,AAA,1,2,5000", "v1,AAA,NaN,2,5000", "v1,AAA,1,inf,5000",
               "v1,AAA,2,1,5000", "v1,AAA,1,2,4999", "v1,AAA,1,2,20001"):
    assert parse(record, 20000) is None, record
PY
cd -
```

Zanim uruchomisz którykolwiek program UDP, sprawdź, który interfejs wybierze Linux. `IP_MULTICAST_LOOP` włącza lokalną kopię datagramu. Nie wybiera `lo` ani nie blokuje wysyłki do sieci.

```bash
ip -4 route get 239.255.0.1
ip -br -4 addr
ip link show
```

<!-- OUTPUT: ip -4 route get 239.255.0.1 (host) -->

Sprawdź nazwę interfejsu (`dev`) i adres źródłowy (`src`). Potrzebujesz aktywnego interfejsu z adresem IPv4 i flagą `MULTICAST` w sieci, w której wolno wysyłać ruch testowy. Jeśli trasa jest właściwa, nic nie zmieniaj. W przeciwnym razie przenieś ćwiczenie do odizolowanej maszyny wirtualnej.

Tylko gdy **brakuje trasy** i administrujesz tą maszyną wirtualną, możesz dodać trasę do jednej grupy. W osobnym terminalu ustaw `dev` na nazwę sprawdzonego interfejsu testowego i zostaw terminal otwarty:

```bash
sudo ip route add 239.255.0.1/32 dev "${dev:?set dev first}" metric 5050
ip -4 route get 239.255.0.1
```

Przerwij, jeśli dodanie trasy się nie powiodło lub wynik jest błędny. Tylko zmiana trasy wymaga uprawnień administratora. Po teście (także po nieudanej weryfikacji) usuń trasę poleceniem `sudo ip route del 239.255.0.1/32 dev "$dev" metric 5050` **wyłącznie wtedy, gdy udało ci się ją dodać** i wpis się nie zmienił.

Zbuduj odbiornik na hoście i uruchom każdy z poniższych bloków w osobnym terminalu, w katalogu głównym kursu. Generator wyśle datagramy przez UDP, a odbiornik przekaże je do ekranu przez FIFO:

```bash
cmake -S meta-przestaw/recipes-apps/udp-listener/files -B build-host
cmake --build build-host
mkfifo quotes.fifo
./build-host/udp-listener --output quotes.fifo
```

```bash
python3 meta-przestaw/recipes-trading/quote-screen/files/quote-screen.py --input quotes.fifo
```

```bash
python3 meta-przestaw/recipes-trading/quote-generator/files/quote-generator.py
```

W terminalu odbiornika zobaczysz po jednej linii `from=... payload="v1,..."` na datagram, a na ekranie wiersze `AAA`, `BBB` i `CCC` z cenami zmieniającymi się co sekundę.

Zamknij tylko ekran. W terminalu odbiornika zacznie rosnąć `dropped`. Po ponownym otwarciu ekranu powinien znów rosnąć `forwarded`. Uruchamiaj tylko jeden czytnik, bo dwa podzielą między siebie strumień.

Teraz zatrzymaj generator na ponad 15 sekund. Wiek ofert powinien rosnąć, aż przy każdym wierszu pojawi się `STALE`. Wznów generator, a potem uruchom ponownie sam odbiornik. W obu przypadkach ceny powinny znów się zmieniać bez ponownego uruchamiania ekranu.

Sprawdź jeszcze typ pliku potoku:

```bash
test -p quotes.fifo && ls -l quotes.fifo
```

Litera `p` na początku wyniku `ls` oznacza nazwany potok.

Zatrzymaj wszystkie trzy programy przez `Ctrl-C` i usuń `quotes.fifo` oraz `build-host/`.

Zbuduj nowe receptury:

```bash
kas shell kas.yml -c "bitbake trading-common quote-generator quote-screen udp-listener"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake trading-common quote-generator quote-screen udp-listener" (last lines) -->

Jeśli budowanie zakończyło się bez komunikatów `ERROR:`, mamy już pakiety do wyświetlania notowań z UDP. Zanim zbudujemy obrazy w [lekcji M3.03](../03-product/12-images.md), podłączymy do tego samego ekranu źródło HTTPS.

**Buildroot (pomiń w Yocto)** W [lekcji M5.04](../05-release/20-buildroot.md) zrobimy z tych samych czterech części pakiety Buildroota.

---

[Poprzednia](../02-service/milestone.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](11-https.md)
