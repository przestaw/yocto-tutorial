# M1.03. Cache pobrań i cache stanu współdzielonego

Ustawimy dwa wspólne katalogi: cache pobrań i cache stanu współdzielonego (sstate). Dzięki nim BitBake może wykorzystać pobrane źródła i gotowe wyniki zadań, nawet jeśli kolejny obraz budujemy w innym katalogu.

| Zmienna | Zawartość | Kiedy można użyć ponownie |
| --- | --- | --- |
| `DL_DIR` | pobrane archiwa źródeł i lustra repozytoriów Git | przy każdym budowaniu na tym hoście |
| `SSTATE_DIR` | wyniki poszczególnych zadań | gdy zgadzają się sygnatury zadań |

Te same źródła nie zawsze dają ten sam wynik. Dlatego BitBake oblicza z danych wejściowych każdego zadania jego sygnaturę. Jeśli znajdzie w `SSTATE_DIR` wynik o pasującej sygnaturze, odtworzy go zamiast ponownie wykonywać zadanie.

Utwórz oba katalogi poza repozytorium. W każdej nowej powłoce przed uruchomieniem kas powtórz obie linie z `export`:

```bash
mkdir -p ~/yocto-cache/downloads ~/yocto-cache/sstate
export DL_DIR=~/yocto-cache/downloads
export SSTATE_DIR=~/yocto-cache/sstate
```

Sprawdź, jakie wartości `DL_DIR` i `SSTATE_DIR` narzędzie kas przekazało ze środowiska do BitBake:

```bash
kas shell kas.yml -c "bitbake-getvar --value DL_DIR && bitbake-getvar --value SSTATE_DIR"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar --value DL_DIR && bitbake-getvar --value SSTATE_DIR" -->

Obie ścieżki powinny prowadzić do katalogów w `~/yocto-cache`. Gdy w następnej lekcji zbudujesz pierwszy obraz, w `~/yocto-cache/sstate` pojawią się podkatalogi z wynikami zadań.

**Buildroot (pomiń w Yocto)**

W Buildroocie cache pobrań wskazujesz przez `BR2_DL_DIR` w konfiguracji lub w środowisku. Nie ma jednak odpowiednika sstate dla całych pakietów. Opcja `BR2_CCACHE=y` pozwala zachować tylko wyniki pracy kompilatora, więc po zmianie opcji dotyczącej wielu pakietów trzeba wykonać `make clean all`.

---

[Poprzednia](01-host.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](03-first-image.md)
