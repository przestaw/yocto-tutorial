# M1.02. Wymagania hosta

Przygotujemy hosta, czyli komputer, na którym będziemy budować obrazy. Yocto buduje ze źródeł nie tylko system docelowy, ale też narzędzia hosta i zestaw narzędzi do kompilacji dla systemu docelowego (cross-toolchain). Najpierw sprawdź [wymagania dotyczące pamięci i miejsca na dysku](https://docs.yoctoproject.org/6.0/ref-manual/system-requirements.html).

W kursie używamy Ubuntu 24.04 LTS lub 26.04 LTS. Oba wydania zawierają libcurl w wersji co najmniej 7.85, której wymaga kolektor HTTPS. Zainstaluj pakiety potrzebne do budowania obrazów i wykonywania ćwiczeń na hoście:

```bash
sudo apt-get update
sudo apt-get install -y \
  python3-venv cmake curl openssl libcurl4-openssl-dev build-essential chrpath cpio debianutils diffstat file gawk gcc git \
  iproute2 iputils-ping libacl1 libcrypt-dev locales python3 python3-git \
  python3-jinja2 python3-pexpect python3-pip python3-subunit socat \
  texinfo unzip wget xz-utils zstd
locale --all-locales | grep en_US.utf8
```

<!-- OUTPUT: locale --all-locales | grep en_US.utf8 -->

Ostatnie polecenie powinno wypisać `en_US.utf8`. Jeśli nic nie wypisze, wygeneruj tę lokalizację tak jak w `.github/workflows/ci.yml` na gałęzi `master`: `sudo locale-gen en_US.UTF-8`. Powtórz sprawdzenie.

## Ubuntu i user namespaces

BitBake odcina zadaniom sieć za pomocą przestrzeni nazw użytkownika (user namespaces). Ubuntu od wersji 24.04 domyślnie ogranicza je przez AppArmor. Na takim hoście pierwsze budowanie przerwie się komunikatem:

```text
ERROR: User namespaces are not usable by BitBake, possibly due to AppArmor.
See https://discourse.ubuntu.com/t/ubuntu-24-04-lts-noble-numbat-release-notes/39890#unprivileged-user-namespace-restrictions for more information.
```

VS Code zainstalowany z pakietu `.deb` ma własny profil AppArmor, więc w jego terminalu błąd się nie pojawia, choć w zwykłym terminalu to samo budowanie się przerwie.

Sprawdź ustawienie, zanim zaczniesz:

```bash
sysctl kernel.apparmor_restrict_unprivileged_userns
```

Wartość `1` oznacza, że ograniczenie jest włączone. Najlepiej pozwolić na user namespaces tylko BitBake'owi, a nie całemu systemowi. Służy do tego profil AppArmor. Utwórz go z katalogu głównego kursu:

```bash
sudo tee /etc/apparmor.d/yocto-bitbake >/dev/null <<EOF
abi <abi/4.0>,
include <tunables/global>

# Tylko BitBake, devtool i recipetool z tego checkoutu mogą tworzyć user namespaces.
profile yocto-bitbake $PWD/layers/{bitbake/bin/bitbake{,-*},openembedded-core/scripts/{devtool,recipetool}} flags=(unconfined) {
  userns,
  include if exists <local/yocto-bitbake>
}
EOF
sudo apparmor_parser -r /etc/apparmor.d/yocto-bitbake
```

Profil działa od razu i po restarcie. Obejmuje tylko ścieżki tego checkoutu, więc po przeniesieniu repozytorium utwórz go ponownie. Ścieżka nie może zawierać spacji. Więcej o takich profilach piszą [informacje o wydaniu Ubuntu 24.04](https://discourse.ubuntu.com/t/ubuntu-24-04-lts-noble-numbat-release-notes/39890#unprivileged-user-namespace-restrictions).

!!! danger "Szybka alternatywa osłabia ochronę całego systemu"

    To polecenie wyłącza ograniczenie dla wszystkich programów, nie tylko dla BitBake. Ustawienie znika po restarcie. Tego samego polecenia używa CI kursu.

    ```bash
    sudo sysctl -w kernel.apparmor_restrict_unprivileged_userns=0
    ```

Do pobrania repozytoriów i przygotowania konfiguracji BitBake użyjemy narzędzia kas. Zainstaluj je w wirtualnym środowisku Pythona:

```bash
python3 -m venv ~/.venvs/kas
. ~/.venvs/kas/bin/activate
pip install kas
kas --version
```

<!-- OUTPUT: kas --version -->

Jeśli widzisz numer wersji kas, możesz już korzystać z narzędzia w tym terminalu. W każdym nowym terminalu najpierw aktywuj środowisko poleceniem `. ~/.venvs/kas/bin/activate`.

## Poky w 6.0

Zbudujemy Poky, referencyjną dystrybucję Yocto Project. Od wersji 6.0 zamiast jednego repozytorium `poky` potrzebujemy trzech: `bitbake`, `openembedded-core` i `meta-yocto`. Przewodnik Quick Build używa do ich przygotowania narzędzia `bitbake-setup`. My opiszemy je w pliku `kas.yml` w formacie kas 14.

W sekcji `repos:` sprawdź, które katalogi kas ma dodać jako warstwy, czyli zbiory receptur i konfiguracji. Gdyby mapa `layers` była pusta, kas dodałby katalog główny repozytorium. Wyłączamy to zachowanie wpisem `.: disabled` dla BitBake, a do czasu M2 także dla repozytorium kursu:

```yaml
repos:
  yocto-tutorial:
    layers:
      .: disabled

  bitbake:
    url: https://git.openembedded.org/bitbake
    branch: "2.18"
    path: layers/bitbake
    layers:
      .: disabled

  openembedded-core:
    url: https://git.openembedded.org/openembedded-core
    branch: wrynose
    path: layers/openembedded-core
    layers:
      meta:

  meta-yocto:
    url: https://git.yoctoproject.org/meta-yocto
    branch: wrynose
    path: layers/meta-yocto
    layers:
      meta-poky:
      meta-yocto-bsp:
```

Na tej podstawie kas sklonuje zewnętrzne repozytoria do `layers/` i wygeneruje pliki `build/conf/local.conf` oraz `build/conf/bblayers.conf`.

CMake wie, jak zbudować nasz program, ale potrzebuje do tego kompilatora i bibliotek. Ich budowę opisują osobne receptury. BitBake ustala kolejność zadań ze wszystkich receptur tak, żeby kompilator skrośny i biblioteki były gotowe, gdy przyjdzie czas na uruchomienie CMake.

O płytce docelowej i ustawieniach kernela decyduje `MACHINE`. Zmienna `DISTRO` określa m.in. system inicjalizacji, a receptura obrazu wskazuje pakiety do zainstalowania.

Zanim pobierzesz źródła, wyświetl scaloną konfigurację:

```bash
kas dump kas.yml
```

Odszukaj w niej `qemux86-64` i trzy zewnętrzne repozytoria. Ta sama gałąź może z czasem wskazywać inny commit. Jeśli chcesz porównać wyniki, przed każdym budowaniem zapisz rewizje poleceniem `kas dump --resolve-refs kas.yml`.

Przed pierwszym budowaniem ustawimy wspólne katalogi, żeby BitBake nie pobierał tych samych źródeł za każdym razem.

---

[Poprzednia](00-quotes.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](02-caches.md)
