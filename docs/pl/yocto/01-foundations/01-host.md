# 1. Wymagania hosta

**Cel:** Przygotujesz Ubuntu i sprawdzisz konfigurację kas.

**Czas:** [konfiguracja hosta](../index.md#pomiar-czasu) · bez budowania

**Wymaga:** [0. Skąd się biorą notowania](00-quotes.md)

## Kroki

Yocto buduje ze źródeł cross-toolchain, narzędzia hosta i system docelowy.
Host potrzebuje miejsca na dysku, pamięci i określonego zestawu pakietów.

W tym kursie budujemy obrazy na Ubuntu 24.04 LTS lub 26.04 LTS. Oba wydania dostarczają libcurl w wersji co najmniej 7.85, której wymaga kolektor HTTPS. Sprawdź [wymagania dotyczące pamięci i miejsca na dysku](https://docs.yoctoproject.org/6.0/ref-manual/system-requirements.html), a następnie zainstaluj narzędzia do budowy obrazów i ćwiczeń na hoście:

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

Ostatnie polecenie wypisuje `en_US.utf8`. Jeśli nic nie wypisze, najpierw włącz tę lokalizację.

Zainstaluj kas w wirtualnym środowisku Pythona:

```bash
python3 -m venv ~/.venvs/kas
. ~/.venvs/kas/bin/activate
pip install kas
kas --version
```

<!-- OUTPUT: kas --version -->

Projekt używa formatu konfiguracji kas 14. Przed pobraniem źródeł sprawdź scaloną konfigurację.

### Poky w 6.0

Poky to referencyjna dystrybucja Yocto Project.
Od wersji 6.0 nie jest jednym repozytorium Git `poky`.
Build korzysta z trzech repozytoriów: `bitbake`, `openembedded-core` i `meta-yocto`.
Przewodnik Quick Build przygotowuje je narzędziem `bitbake-setup`. Ten kurs używa kas.

Sekcja `repos:` w `kas.yml` wymienia te trzy repozytoria:

Pusta mapa `layers` dodałaby katalog główny repozytorium jako warstwę. Ustaw `.: disabled` dla BitBake i do czasu M2 również dla repozytorium kursu.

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

kas klonuje je do `layers/` i generuje `build/conf/local.conf` oraz `build/conf/bblayers.conf`.

CMake wie, jak zbudować program. BitBake ustala kolejność zadań z wielu receptur, w tym budowy kompilatora skrośnego i bibliotek, które później znajdzie CMake. `MACHINE` wybiera płytę i ustawienia kernela. `DISTRO` określa m.in. system inicjalizacji. Obraz wybiera pakiety dla urządzenia. Gałęzie powyżej się zmieniają. Przed porównaniem buildów zapisz rewizje za pomocą `kas dump --resolve-refs kas.yml`.

## Sprawdzenie

```bash
kas dump kas.yml
```

Znajdź qemux86-64 i trzy repozytoria zewnętrzne.

## Pułapki

Włącz środowisko wirtualne w każdym terminalu. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](00-quotes.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](02-caches.md)
