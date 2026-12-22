# M5.09. Aktualizacja `udp-listener` bez ponownego budowania obrazu

Zaktualizujemy odbiornik w działającym systemie, instalując tylko jeden pakiet. Po wpisach w dzienniku poznamy, czy działa już nowa wersja, a na ekranie sprawdzimy, czy nadal docierają notowania.

Zachowaj `lab.pem` z [M3.02](../03-product/11-https.md), bo BitBake parsuje recepturę kolektora także dla obrazu offline.

Zapisz zmiany z lekcji M5.01 w commicie na własnej gałęzi. Gdy drzewo robocze będzie czyste, przejdź w katalogu głównym repozytorium do tagu z [plikami do M5.09](https://github.com/przestaw/yocto-tutorial/tree/m5-1-updates):

```bash
git status --short
git switch --detach m5-1-updates
```

## 1. Przygotuj obraz z menedżerem pakietów

W M5 sprawdzaliśmy obraz samodzielny z zablokowanym hasłem roota. Teraz potrzebujemy wariantu **screen** dla `qemux86-64` z zapisywalnym systemem plików, bez `prod.yml` i `read-only.yml`. W pierwotnej konfiguracji ekranu nie włączyliśmy bazy pakietów, więc najpierw musimy przygotować obraz bazowy. Wystarczy zbudować go raz. Jeśli masz już obraz z poniższymi ustawieniami, możesz go użyć.

```bash
export KAS_BUILD_DIR="$PWD/build-m51"
base=kas.yml:kas/trading-screen.yml:kas/updates.yml
kas build "$base"
```

`kas/updates.yml` wybiera format `package_ipk`. Dzięki `package-management` w obrazie zostają `opkg` i baza zainstalowanych pakietów. Do pobrania pliku posłuży `curl`. Zobacz [zarządzanie pakietami w działającym systemie](https://docs.yoctoproject.org/6.0/dev-manual/packages.html#using-runtime-package-management).

## 2. Zbuduj aktualizację zamiast obrazu

W tym samym terminalu hosta dołącz `kas/updates-r1.yml`. Wersja programu (`PV`) pozostaje taka sama: `1.0`. Tylko dla `udp-listener` podnosimy rewizję receptury (`PR`) z `r0` do `r1`. Łatka z katalogu `meta-przestaw/recipes-apps/udp-listener/files/` dodaje `listener-r1` do każdego wpisu o odebranym datagramie. Nie zmienia bajtów zapisywanych do FIFO.

```bash
update="$base:kas/updates-r1.yml"
kas build --target udp-listener "$update"
```

BitBake może zbudować zależności i utworzyć dodatkowe pakiety, ale nie musi ponownie składać systemu plików. Skopiuj do nowego katalogu tylko pakiet z programem dla wybranej architektury:

```bash
kas shell "$update" -c '
  set -e
  dir=$(bitbake-getvar -r udp-listener --value DEPLOY_DIR_IPK)
  arch=$(bitbake-getvar -r udp-listener --value PACKAGE_ARCH)
  mkdir public-ipk
  cp "$dir/$arch/udp-listener_1.0-r1_$arch.ipk" public-ipk/listener.ipk
  sha256sum public-ipk/listener.ipk
'
```

Zanotuj sumę kontrolną. Jeśli `public-ipk` już istnieje, przenieś stary katalog w inne miejsce przed powtórzeniem kopiowania. W tym terminalu uruchom **pierwotny** obraz:

```bash
kas shell "$base" -c "runqemu qemux86-64 trading-screen-image nographic slirp snapshot"
```

## 3. Sprawdź stan początkowy i zainstaluj jeden plik

W QEMU zaloguj się jako `root`. Sprawdź, czy masz wersję `1.0-r0` i czy w najnowszych wpisach o datagramach nie ma jeszcze znacznika `listener-r1`. Żeby po aktualizacji wykryć ewentualne zmiany wśród pozostałych pakietów, zapisz sumę kontrolną listy ich nazw i wersji.

```text
# opkg status udp-listener
# journalctl -b -u udp-listener -n 10 --no-pager
# others() { opkg list-installed | grep -v '^udp-listener ' | sort | sha256sum; }
# others > /run/others.before
```

W drugim terminalu **hosta** przejdź do katalogu głównego repozytorium i udostępnij tylko przygotowany plik, nie całe repozytorium:

```bash
python3 -m http.server 8080 --bind 127.0.0.1 --directory build-m51/public-ipk
```

Wróć do **QEMU**. Dzięki SLIRP pod adresem `10.0.2.2` masz dostęp do interfejsu zwrotnego hosta. Pobierz pakiet i oblicz jego sumę kontrolną:

```text
# curl -fS http://10.0.2.2:8080/listener.ipk -o /run/listener.ipk && sha256sum /run/listener.ipk
```

Jeśli pobieranie się nie powiodło lub suma różni się od tej na hoście, przerwij ćwiczenie. Jeśli sumy są zgodne, zainstaluj pobrany pakiet i uruchom odbiornik ponownie. Wszystkie zależności są już w systemie, więc nie potrzebujesz indeksu repozytorium pakietów ani aktualizacji całego systemu.

```text
# opkg install /run/listener.ipk && systemctl restart udp-listener
```

## 4. Sprawdź aktualizację i uruchom system ponownie

Poczekaj na kolejne datagramy. W tej samej powłoce w QEMU sprawdź wersję pakietu, porównaj sumy kontrolne i obejrzyj notowania:

```text
# opkg status udp-listener
# others
# cat /run/others.before
# systemctl is-active udp-listener
# journalctl -b -u udp-listener -n 20 --no-pager | grep 'listener-r1 from='
# su - operator -c quote-screen
```

Zainstalowana powinna być wersja `1.0-r1`, a sumy dla pozostałych pakietów powinny być identyczne. Sprawdź, czy odbiornik działa i czy w dzienniku pojawiły się wpisy z nowym znacznikiem. Na ekranie powinny się zmieniać ceny `AAA`, `BBB` i `CCC`.

Wyjdź z ekranu przez Ctrl-C. W terminalu serwera HTTP naciśnij Ctrl-C, a w QEMU wykonaj `poweroff`. Uruchom system ponownie tym samym poleceniem `runqemu` i sprawdź wynik `opkg status udp-listener`. W trybie `snapshot` QEMU odrzuca zmiany po wyłączeniu maszyny, więc znów zobaczysz wersję `1.0-r0`. Wyłącz maszynę.

- Jeśli brakuje `opkg` albo wpisu o zainstalowanym odbiorniku, sprawdź konfigurację obrazu bazowego. Samo zbudowanie IPK nie doda bazy do działającego systemu.
- Jeśli `opkg` zgłasza brak zależności lub niewłaściwą architekturę, sprawdź katalog budowania i wybraną maszynę. Nie wymuszaj instalacji.
- Jeśli nie docierają datagramy, sprawdź trasę multicast i generator jak w [lekcji M3.03](../03-product/12-images.md).

Manifest obrazu i SBOM nadal opisują wersję bazową. W ćwiczeniu przesyłamy niepodpisany pakiet przez HTTP i korzystamy z [migawki QEMU](https://docs.yoctoproject.org/6.0/dev-manual/qemu.html). Porównanie sum nie potwierdza pochodzenia pakietu, a migawka nie zastępuje mechanizmu wycofywania aktualizacji w systemie produkcyjnym.

[Typowe błędy](21-errors.md)

## Sprawdź się

??? question "Po co budować obraz bazowy, skoro aktualizacja nie wymaga nowego obrazu?"

    Potrzebujesz zapisywalnego systemu plików, `opkg` i jego bazy. Gdy są już na miejscu, do kolejnej aktualizacji odbiornika wystarczy pakiet.

??? question "Po co zmieniać PR, skoro wersja projektu C++ to nadal 1.0?"

    Łatka zmienia program w pakiecie. Wyższa rewizja pozwala menedżerowi pakietów odróżnić aktualizację od zainstalowanej wersji.

??? question "Czego dowodzi znacznik w dzienniku, a czego nie potwierdzi opkg status?"

    Stan pakietu mówi, którą wersję zainstalowano. Dopiero znacznik potwierdza, że działający odbiornik wykonał zmieniony kod po odebraniu datagramu. Na ekranie sprawdzasz osobno, czy przez FIFO nadal płyną poprawne notowania.

---

[Poprzednia](milestone.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](26-tests.md)
