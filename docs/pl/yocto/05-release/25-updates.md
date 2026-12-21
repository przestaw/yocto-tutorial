# M5.1. Aktualizacja `udp-listener` bez ponownego budowania obrazu

**Cel:** Zaktualizujesz odbiornik jednym pakietem IPK i sprawdzisz, czy notowania nadal trafiają na ekran.

**Czas:** [aktualizacja pakietu](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [M5](milestone.md), Yocto 6.0 Wrynose i własnego `lab.pem` z [lekcji 11](../03-product/11-https.md). BitBake parsuje recepturę kolektora również dla ekranu offline.

## Kroki

Na gałęzi `kurs_pl` znajdziesz [pliki do M5.1](https://github.com/przestaw/yocto-tutorial/tree/m5-1-updates-pl). Najpierw zapisz zmiany z lekcji 17 na własnej gałęzi. Polecenia wykonuj w katalogu głównym repozytorium.

```bash
git status --short
git switch --detach m5-1-updates-pl
```

### 1. Przygotuj obraz z menedżerem pakietów

W M5 sprawdzaliśmy obraz standalone z blokadą konta root. Teraz potrzebujemy zapisywalnego obrazu **screen** dla `qemux86-64`, bez `prod.yml` i `read-only.yml`. W pierwotnej konfiguracji ekranu nie włączyliśmy bazy pakietów. Zbuduj obraz bazowy raz. Jeśli masz już obraz z poniższymi ustawieniami, możesz go użyć.

```bash
export KAS_BUILD_DIR="$PWD/build-m51"
base=kas.yml:kas/trading-screen.yml:kas/updates.yml
kas build "$base"
```

`kas/updates.yml` wybiera format `package_ipk`. Dzięki `package-management` w obrazie zostają `opkg` i baza zainstalowanych pakietów. Do pobrania pliku posłuży `curl`. Zobacz [zarządzanie pakietami w działającym systemie](https://docs.yoctoproject.org/6.0/dev-manual/packages.html#using-runtime-package-management).

### 2. Zbuduj aktualizację zamiast obrazu

W tym samym terminalu hosta dołącz `kas/updates-r1.yml`. Wersja programu (`PV`) pozostaje taka sama: `1.0`. Tylko dla `udp-listener` podnosimy rewizję receptury (`PR`) z `r0` do `r1`. Łatka z katalogu `meta-przestaw/recipes-apps/udp-listener/files/` dodaje `listener-r1` do każdego wpisu o odebranym datagramie. Nie zmienia bajtów zapisywanych do FIFO.

```bash
update="$base:kas/updates-r1.yml"
kas build --target udp-listener "$update"
```

BitBake może zbudować zależności i utworzyć pakiety dodatkowe. Nie musi ponownie składać systemu plików. Wybierz tylko pakiet z programem dla architektury z tego buildu i skopiuj go do nowego katalogu:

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

### 3. Sprawdź stan początkowy i zainstaluj jeden plik

Na konsoli gościa zaloguj się jako `root`. Sprawdź, czy masz wersję `1.0-r0` i świeże wpisy o datagramach bez `listener-r1`. Zapisz sumę kontrolną listy nazw i wersji pozostałych pakietów.

```bash
opkg status udp-listener
journalctl -b -u udp-listener -n 10 --no-pager
others() { opkg list-installed | grep -v '^udp-listener ' | sort | sha256sum; }
others > /run/others.before
```

W drugim terminalu **hosta** udostępnij tylko przygotowany plik, nie całe repozytorium:

```bash
python3 -m http.server 8080 --bind 127.0.0.1 --directory build-m51/public-ipk
```

W **gościu** pod adresem `10.0.2.2` masz przez SLIRP dostęp do interfejsu zwrotnego hosta:

```bash
curl -fS http://10.0.2.2:8080/listener.ipk -o /run/listener.ipk &&
sha256sum /run/listener.ipk
```

Jeśli pobieranie się nie powiodło lub suma różni się od tej na hoście, przerwij ćwiczenie. Wszystkie zależności są już zainstalowane, więc wystarczy lokalny plik. Nie potrzebujesz indeksu repozytorium pakietów ani aktualizacji całego systemu.

```bash
opkg install /run/listener.ipk &&
systemctl restart udp-listener
```

## Sprawdzenie

Poczekaj na kolejne datagramy. W tej samej powłoce gościa wykonaj:

```bash
opkg status udp-listener
others
cat /run/others.before
systemctl is-active udp-listener
journalctl -b -u udp-listener -n 20 --no-pager | grep 'listener-r1 from='
su - operator -c quote-screen
```

Sprawdź, czy zainstalowana jest wersja `1.0-r1`, sumy dla pozostałych pakietów są identyczne, odbiornik działa, w dzienniku widać oznaczone datagramy, a ceny `AAA`, `BBB` i `CCC` się zmieniają. Wyjdź z ekranu przez Ctrl-C. Zatrzymaj serwer HTTP przez Ctrl-C w jego terminalu, a w gościu wykonaj `poweroff`. Ponownie uruchom gościa tym samym poleceniem `runqemu` i sprawdź `opkg status udp-listener`. Tryb `snapshot` odrzucił aktualizację, więc w obrazie bazowym nadal ma być `1.0-r0`. Wyłącz gościa.

## Pułapki

- Brakuje `opkg` albo wpisu o zainstalowanym odbiorniku? Sprawdź konfigurację obrazu bazowego. Samo zbudowanie IPK nie doda bazy do działającego gościa.
- Jeśli `opkg` zgłasza brak zależności lub złą architekturę, sprawdź katalog buildu i maszynę. Nie wymuszaj instalacji. Jeśli nie docierają datagramy, sprawdź trasę multicast i generator jak w [lekcji 12](../03-product/12-images.md).

Manifest obrazu i SBOM nadal opisują wersję bazową. W ćwiczeniu przesyłamy niepodpisany pakiet przez HTTP i korzystamy z [migawki QEMU](https://docs.yoctoproject.org/6.0/dev-manual/qemu.html). To nie zapewnia weryfikacji pochodzenia pakietu ani wycofania aktualizacji na produkcji.

[Typowe błędy](21-errors.md)

## Sprawdź się

??? question "Po co budować obraz bazowy, skoro aktualizacja nie wymaga nowego obrazu?"

    Potrzebujesz zapisywalnego systemu plików, `opkg` i jego bazy. Gdy są już na miejscu, do kolejnej aktualizacji odbiornika wystarczy pakiet.

??? question "Po co zmieniać PR, skoro wersja projektu C++ to nadal 1.0?"

    Łatka zmienia program w pakiecie. Wyższa rewizja pozwala menedżerowi pakietów odróżnić aktualizację od zainstalowanej wersji.

??? question "Czego dowodzi znacznik w dzienniku, a czego nie potwierdzi opkg status?"

    Działający odbiornik wykonał zmieniony kod po odebraniu datagramu. Osobno na ekranie sprawdzasz, czy przez FIFO nadal płyną poprawne notowania.

---

[Poprzednia](milestone.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](26-tests.md)
