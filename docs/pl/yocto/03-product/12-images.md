# M3.03. Ćwiczenie: dwa obrazy i ich pliki kas

Zbudujemy osobne obrazy dla UDP i HTTPS. Gdybyśmy oba oparli na `przestaw-image.bb`, do obrazu z kolektorem HTTPS trafiłby też zbędny odbiornik UDP.

W obu obrazach potrzebujemy jednak tego samego ekranu i konta operatora. Umieść wspólną konfigurację w `meta-przestaw/recipes-core/images/trading-common.inc`:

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

W recepturze pierwszego obrazu dołącz wspólną konfigurację i dodaj generator z odbiornikiem UDP:

`meta-przestaw/recipes-core/images/trading-screen-image.bb`:

```bitbake
SUMMARY = "Trading screen fed by UDP multicast test quotes"

require trading-common.inc

IMAGE_INSTALL += " \
    quote-generator \
    udp-listener \
"
```

W drugim obrazie zamiast tej pary zainstaluj kolektor i curl:

`meta-przestaw/recipes-core/images/trading-standalone-image.bb`:

```bitbake
SUMMARY = "Standalone trading screen fed by an HTTPS collector"

require trading-common.inc

IMAGE_INSTALL += "quote-collector curl"
```

Receptura obrazu nie tworzy kolejnego pakietu. Z istniejących pakietów składa główny system plików i zapisuje go w formatach określonych przez `IMAGE_FSTYPES`. W `IMAGE_INSTALL` podajemy nazwy pakietów, a nie receptur. Dzięki podziałowi z [lekcji M2.05](../02-service/08-packages.md) możemy więc wybrać tylko niektóre pakiety z danej receptury.

Plik `.inc` nie pasuje do wzorca dla receptur `.bb` w `BBFILES`. Dołączamy go więc jawnie przez `require`. BitBake szuka pliku obok receptury i przerywa budowanie, jeśli go nie znajdzie. Gdybyśmy użyli `include`, BitBake pominąłby brakujący plik bez ostrzeżenia.

## Pliki kas

Na x86-64 oba obrazy korzystają z konfiguracji w `kas.yml`. W gotowej wersji M3 domyślnym celem jest `trading-screen-image`, ale chcemy sami wybierać obraz przy każdym budowaniu. Dlatego dla każdego obrazu przygotujemy krótki plik z nazwą celu.

Gdy oddzielisz nazwy plików znakiem `:`, kas połączy ich ustawienia. Jeśli podasz cel w obu plikach, obowiązuje ten z drugiego. Utwórz katalog na oba warianty:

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

Na razie zbudujemy oba obrazy dla x86-64. W tabeli znajdziesz też polecenia dla ARM, ale użyjesz ich dopiero w [lekcji M4.04](../04-system/16-arm64.md), gdy będziesz mieć plik dla drugiej maszyny.

| Obraz | Maszyna | Polecenie |
| --- | --- | --- |
| `trading-screen-image` | `qemux86-64` | `kas build kas.yml:kas/trading-screen.yml` |
| `trading-screen-image` | `qemuarm64` | `kas build kas-qemuarm64.yml:kas/trading-screen.yml` |
| `trading-standalone-image` | `qemux86-64` | `kas build kas.yml:kas/trading-standalone.yml` |
| `trading-standalone-image` | `qemuarm64` | `kas build kas-qemuarm64.yml:kas/trading-standalone.yml` |

Zanim zaczniesz budowanie, wykonaj `kas dump kas.yml:kas/trading-screen.yml`. Sprawdź wynik połączenia plików: `machine` powinno wskazywać `qemux86-64`, a `target` zawierać `trading-screen-image`. Uruchamiaj tylko jedną maszynę wirtualną naraz. Przed uruchomieniem kolejnej zamknij poprzednią poleceniem `poweroff`.

## Multicast UDP w QEMU

Zbuduj i uruchom obraz z generatorem:

```bash
kas build kas.yml:kas/trading-screen.yml
kas shell kas.yml:kas/trading-screen.yml -c "runqemu qemux86-64 trading-screen-image nographic slirp"
```

<!-- OUTPUT: kas build kas.yml:kas/trading-screen.yml (last lines) -->

W QEMU zaloguj się jako `root`. Sprawdź trasę do grupy multicastowej, stan usług i uprawnienia do potoku:

```text
# ip -4 route get 239.255.0.1
# systemctl status quote-generator udp-listener
# ls -l /run/trading/
# id operator
```

<!-- OUTPUT: systemctl status quote-generator udp-listener; ls -l /run/trading/; id operator (guest) -->

Obie usługi powinny być w stanie `active (running)`. Wpis dla `/run/trading/quotes.fifo` powinien zaczynać się od `p`. Sprawdź, czy potok należy do grupy `trading` i czy `id operator` wymienia tę grupę. To dzięki niej operator może czytać notowania.

Upewnij się, że w obrazie nie ma kolektora HTTPS, a Python może zaimportować moduły generatora. Następnie uruchom ekran jako operator:

```text
# test ! -e /usr/bin/quote-collector
# python3 -c 'import argparse, math, random, socket'
# su - operator -c 'test -r /run/trading/quotes.fifo && quote-screen'
```

Na ekranie powinny się zmieniać ceny `AAA`, `BBB` i `CCC`. Zamknij ekran przez `Ctrl-C`.

> Jeśli nie widzisz notowań, sprawdź trasę jak w [lekcji M3.01](../03-product/10-fifo.md), tym razem w QEMU, nie na hoście. Jeśli usługi wystartowały przed zakończeniem konfiguracji DHCP, po pojawieniu się trasy wykonaj `systemctl restart udp-listener quote-generator`. W wyniku `journalctl -u udp-listener -b` szukaj linii z `payload=`.

## HTTPS w QEMU

Po wyłączeniu pierwszej maszyny zbuduj i uruchom obraz z kolektorem:

```bash
kas build kas.yml:kas/trading-standalone.yml
kas shell kas.yml:kas/trading-standalone.yml -c "runqemu qemux86-64 trading-standalone-image nographic slirp"
```

<!-- OUTPUT: kas build kas.yml:kas/trading-standalone.yml (last lines) -->

Jeśli `feed.py` nie działa, uruchom go na hoście jak w [lekcji M3.02](../03-product/11-https.md). Porównaj czas w QEMU z czasem na hoście i upewnij się, że w obrazie nie ma odbiornika UDP ani generatora. Powtórz obie próby TLS. Przed uruchomieniem ekranu sprawdź jeszcze stan i dziennik kolektora:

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

Pierwsza próba powinna zakończyć się błędem weryfikacji certyfikatu, a druga zwrócić notowanie `AAA`. Cena pozostaje stała, ale z każdym nowym notowaniem zmienia się znacznik czasu, więc wiek oferty na ekranie regularnie spada. Zatrzymaj serwer na hoście i sprawdź, czy wiek oferty rośnie. Przed uruchomieniem kolejnej maszyny wirtualnej ponownie włącz serwer.

Adres hosta `10.0.2.2` zależy od konfiguracji SLIRP. Sprawdź argumenty QEMU i przetestuj URL w systemie gościa. Jeśli host ma inny adres, zmień pole SAN certyfikatu i URL, uruchom serwer ponownie i przebuduj obraz. Nie wyłączaj weryfikacji certyfikatu opcją `-k`.

Oba obrazy korzystają już z tego samego ekranu. Na koniec modułu sprawdzimy, jak po notowaniach rozpoznać, które źródło działa.

---

[Poprzednia](11-https.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](milestone.md)
