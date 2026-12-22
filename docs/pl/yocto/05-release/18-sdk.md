# M5.02. SDK dla programistów aplikacji

Zbudujemy `quote-collector` poza BitBake, ale z tym samym kompilatorem i bibliotekami, których użyliśmy do zbudowania obrazu.

Programiście aplikacji wystarczy do tego zestaw narzędzi, czyli SDK (software development kit). Dostarczymy go w postaci skryptu, który zainstaluje kompilator skrośny, biblioteki i nagłówki.

Zbuduj SDK dla obrazu samodzielnego:

```bash
kas shell kas-qemuarm64.yml:kas/trading-standalone.yml -c "bitbake trading-standalone-image -c populate_sdk"
ls build/tmp/deploy/sdk/
```

<!-- OUTPUT: ls build/tmp/deploy/sdk/ -->

Na liście odszukaj instalator z rozszerzeniem `.sh`. Otwórz czystą powłokę w katalogu repozytorium i po wyświetleniu pytania podaj ścieżkę do jednego instalatora dla ARM64. Wczytaj środowisko SDK tylko w tej powłoce.

Zwróć uwagę na dwa katalogi, których ścieżki wypisze powłoka. W pierwszym (natywny sysroot) są narzędzia uruchamiane na hoście, a w drugim (docelowy sysroot) nagłówki i biblioteki zgodne z systemem gościa.

```bash
read -r -p 'SDK installer path: ' installer
sh "$installer" -d "$HOME/sdk/trading-arm64" -y
. "$HOME"/sdk/trading-arm64/environment-setup-*
echo "$CXX"
echo "$OECORE_NATIVE_SYSROOT"
echo "$SDKTARGETSYSROOT"
test -r "$SDKTARGETSYSROOT/usr/include/curl/curl.h"
cmake -S meta-przestaw/recipes-trading/quote-collector/files -B build-sdk-arm64 \
  -DCMAKE_TOOLCHAIN_FILE="$OECORE_NATIVE_SYSROOT/usr/share/cmake/OEToolchainConfig.cmake"
cmake --build build-sdk-arm64
grep -i 'curl.*:.*=' build-sdk-arm64/CMakeCache.txt
file build-sdk-arm64/quote-collector
```

<!-- OUTPUT: file build-sdk-arm64/quote-collector -->

Sprawdź, czy ścieżki do libcurl prowadzą do docelowego sysroot i czy wynik kompilacji to plik ELF dla AArch64.

Jeśli w SDK brakuje narzędzia albo nagłówków, dodaj w `kas.yml` pod kluczem `local_conf_header:` osobny blok `sdk:`. Konfiguracja ARM64 dołącza ten plik. Wpisz tylko potrzebne linie:

```yaml
  sdk: |
    TOOLCHAIN_HOST_TASK:append = " nativesdk-cmake"
    TOOLCHAIN_TARGET_TASK:append = " curl-dev"
```

Pierwsza linia dodaje plik konfiguracji narzędzi dla CMake, a druga nagłówki curl. Nazwę pakietu z nagłówkami sprawdzisz tak jak w [lekcji M2.05](../02-service/08-packages.md). Spacja na początku wartości jest potrzebna, bo `:append` nie dodaje separatora. Po zmianie ponownie wygeneruj i zainstaluj SDK, a próbę powtórz w czystym katalogu budowania.

SDK pokazuje, z czym kompilujemy. Co z tego faktycznie trafiło do obrazu, powiedzą manifesty z następnej lekcji.

---

[Poprzednia](17-devtool.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](19-sbom.md)
