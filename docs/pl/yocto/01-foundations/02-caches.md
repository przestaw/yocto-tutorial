# 2. Cache pobrań i cache stanu współdzielonego

**Cel:** Udostępnisz pobrania i wyniki zadań kolejnym buildom.

**Czas:** [konfiguracja cache](../index.md#pomiar-czasu) · bez budowania

**Wymaga:** [1. Wymagania hosta](01-host.md)

## Kroki

Dwa obrazy i dwie maszyny oznaczają wiele buildów.
Bez wspólnego cache każdy katalog budowania pobiera i kompiluje te same źródła od nowa.

Yocto używa dwóch cache:

| Zmienna | Zawartość | Współdzielony między |
| --- | --- | --- |
| `DL_DIR` | pobrane archiwa źródeł i lustra repozytoriów Git | wszystkimi buildami na hoście |
| `SSTATE_DIR` | wyniki pojedynczych zadań (shared state, sstate) | buildami o zgodnych sygnaturach zadań |

BitBake liczy sygnaturę każdego zadania z jego danych wejściowych.
Jeśli sygnatura pasuje do obiektu w `SSTATE_DIR`, BitBake odtwarza ten obiekt i pomija zadanie.

Przed każdym uruchomieniem kas ustaw oba katalogi poza repozytorium:

```bash
mkdir -p ~/yocto-cache/downloads ~/yocto-cache/sstate
export DL_DIR=~/yocto-cache/downloads
export SSTATE_DIR=~/yocto-cache/sstate
```

kas przekazuje `DL_DIR` i `SSTATE_DIR` ze środowiska do buildu.

Sprawdź wartości, których używa BitBake:

```bash
kas shell kas.yml -c "bitbake-getvar --value DL_DIR && bitbake-getvar --value SSTATE_DIR"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar --value DL_DIR && bitbake-getvar --value SSTATE_DIR" -->

Obie linie pokazują ścieżki w `~/yocto-cache`.
Po pierwszym buildzie `~/yocto-cache/sstate` zawiera podkatalogi.

**Dla porównania: Buildroot (pomiń w Yocto).**
Cache pobrań ustawiasz przez `BR2_DL_DIR` w konfiguracji albo w zmiennej środowiskowej.
Buildroot nie ma stanu współdzielonego dla całych pakietów.
`BR2_CCACHE=y` przechowuje tylko wyniki kompilatora.
Zmiana opcji, która dotyczy wielu pakietów, wymaga `make clean all`.

## Sprawdzenie

```bash
kas shell kas.yml -c "bitbake-getvar --value DL_DIR && bitbake-getvar --value SSTATE_DIR"
```

Obie ścieżki wskazują poza katalog repozytorium.

## Pułapki

Eksport zmiennej nie zmienia innych otwartych powłok. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](01-host.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](03-first-image.md)
