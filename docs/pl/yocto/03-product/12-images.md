# 12. Ćwiczenie: dwa obrazy i ich pliki kas

**Cel:** Wybierzesz źródło przez zmianę obrazu.

**Czas:** [dwie sesje QEMU](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [11. Ćwiczenie: kolektor HTTPS z libcurl](11-https.md)

## Kroki

Co można usunąć? Gdybyśmy wczytali `przestaw-image.bb`, obraz samodzielny dostałby zbędny odbiornik UDP. W `meta-przestaw/recipes-core/images/trading-common.inc` umieść tylko wspólne pakiety i konto:

```bitbake
LICENSE = "MIT"

inherit core-image extrausers features_check

REQUIRED_DISTRO_FEATURES = "systemd"

IMAGE_FEATURES += "ssh-server-dropbear"

IMAGE_INSTALL += " \
    quote-screen \
    iproute2 \
"

EXTRA_USERS_PARAMS = " \
    useradd -m -g users -s /bin/sh -G trading operator; \
"

# Opcjonalnie zamontuj główny system plików tylko do odczytu.
# IMAGE_FEATURES += "read-only-rootfs"
```

`meta-przestaw/recipes-core/images/trading-screen-image.bb`:

```bitbake
SUMMARY = "Trading screen fed by UDP multicast test quotes"

require trading-common.inc

IMAGE_INSTALL += " \
    quote-generator \
    udp-listener \
"
```

`meta-przestaw/recipes-core/images/trading-standalone-image.bb`:

```bitbake
SUMMARY = "Standalone trading screen fed by an HTTPS collector"

require trading-common.inc

IMAGE_INSTALL += "quote-collector curl"
```

Receptura obrazu nie tworzy pakietu. Zbiera pakiety w główny system plików i zapisuje go w formatach z `IMAGE_FSTYPES`. `IMAGE_INSTALL` wymienia pakiety, a nie receptury, i dlatego podział z [lekcji 8](../02-service/08-packages.md) się opłaca.

`BBFILES` nie znajdzie pliku `.inc`, bo jego nazwa nie kończy się na `.bb`. `require` szuka go obok receptury, która go dołącza, i przerywa budowanie, jeśli pliku brakuje. `include` po cichu pominąłby brakujący plik.

### Pliki kas

Na x86-64 użyj `kas.yml`. W M3 domyślnym celem jest `trading-screen-image`. Poniższe pliki wybierają cel jawnie.
kas scala kilka plików podanych po `:`. Późniejszy plik nadpisuje wcześniejszy.

```bash
mkdir -p kas
```

`kas/trading-screen.yml`:

```yaml
header:
  version: 14

target:
  - trading-screen-image
```

`kas/trading-standalone.yml`:

```yaml
header:
  version: 14

target:
  - trading-standalone-image
```

Teraz zbuduj obrazy x86. Poleceń dla ARM użyj w [lekcji 16](../04-system/16-arm64.md), gdy będziesz mieć plik dla drugiej maszyny.

| Obraz | Maszyna | Polecenie |
| --- | --- | --- |
| `trading-screen-image` | `qemux86-64` | `kas build kas.yml:kas/trading-screen.yml` |
| `trading-screen-image` | `qemuarm64` | `kas build kas-qemuarm64.yml:kas/trading-screen.yml` |
| `trading-standalone-image` | `qemux86-64` | `kas build kas.yml:kas/trading-standalone.yml` |
| `trading-standalone-image` | `qemuarm64` | `kas build kas-qemuarm64.yml:kas/trading-standalone.yml` |

Najpierw wykonaj `kas dump kas.yml:kas/trading-screen.yml`. Sprawdź `machine` i `target`. Uruchamiaj po jednym gościu i zamykaj go poleceniem `poweroff` przed zmianą maszyny.

Zbuduj i uruchom obraz offline:

```bash
kas build kas.yml:kas/trading-screen.yml
kas shell kas.yml:kas/trading-screen.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

<!-- OUTPUT: kas build kas.yml:kas/trading-screen.yml (last lines) -->

Sprawdź usługi i FIFO w gościu jako `root`:

```text
# ip -4 route get 239.255.0.1
# systemctl status quote-generator udp-listener
# ls -l /run/trading/
# id operator
```

<!-- OUTPUT: systemctl status quote-generator udp-listener; ls -l /run/trading/; id operator (guest) -->

Obie usługi są w stanie `active (running)`.
Wpis `/run/trading/quotes.fifo` zaczyna się od `p` i należy do grupy `trading`.
`id operator` wymienia grupę `trading`.

```text
# test ! -e /usr/bin/quote-collector
# python3 -c 'import argparse, math, random, socket'
# su - operator -c 'test -r /run/trading/quotes.fifo && quote-screen'
```

Ekran pokazuje wiersze `AAA`, `BBB` i `CCC`, a ceny się zmieniają.
Ekran zamykasz przez `Ctrl-C`.

> Sprawdź trasę w gościu jak w [lekcji 10](../03-product/10-fifo.md), nie na hoście. Jeśli usługi wystartowały przed zakończeniem konfiguracji DHCP, po pojawieniu się trasy wykonaj `systemctl restart udp-listener quote-generator`. W `journalctl -u udp-listener -b` szukaj linii z `payload=`.

Zbuduj i uruchom obraz samodzielny:

```bash
kas build kas.yml:kas/trading-standalone.yml
kas shell kas.yml:kas/trading-standalone.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

<!-- OUTPUT: kas build kas.yml:kas/trading-standalone.yml (last lines) -->

Jeśli `feed.py` nie działa, uruchom go na hoście jak w [lekcji 11](../03-product/11-https.md). Porównaj zegary, sprawdź, czy brakuje obu programów offline, i powtórz obie próby TLS. Zatrzymaj serwer na hoście, obserwuj wiek oferty i uruchom serwer ponownie przed startem kolejnego gościa.

```text
# date -u
# test ! -e /usr/bin/udp-listener && test ! -e /usr/bin/quote-generator
# curl -fsS https://10.0.2.2:8443/quotes
# curl -fsS --cacert /etc/quote-lab.pem https://10.0.2.2:8443/quotes
# systemctl status quote-collector
# journalctl -u quote-collector -b
# su - operator -c quote-screen
```

<!-- OUTPUT: journalctl -u quote-collector -b (guest) -->

Adres `10.0.2.2` zależy od konfiguracji SLIRP. Sprawdź argumenty QEMU i przetestuj URL z gościa. Jeśli adres jest inny, zmień SAN certyfikatu i URL, uruchom serwer ponownie i przebuduj obraz. Nie używaj `-k`.

## Sprawdzenie

W QEMU:

```bash
su - operator -c quote-screen
```

Offline zmieniają się ceny trzech instrumentów. Przez HTTPS przychodzi AAA z nowym znacznikiem czasu i tą samą ceną.

## Pułapki

Adres localhost w gościu nie prowadzi do hosta. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](11-https.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](milestone.md)
