# 18. SDK dla programistów aplikacji

**Cel:** Skompilujesz kolektor dla ARM poza BitBake.

**Czas:** [kompilacja skrośna](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [17. `devtool`: edycja, build i wdrożenie](17-devtool.md)

## Kroki

Programista aplikacji chce budować `quote-collector` tym samym kompilatorem i z tymi samymi bibliotekami co obraz.
Ta osoba nie uruchamia BitBake.

SDK (software development kit) to samoinstalujący się skrypt.
Zawiera cross-kompilator i sysroot z bibliotekami i nagłówkami obrazu.

Zbuduj SDK dla obrazu samodzielnego:

```bash
kas shell kas-qemuarm64.yml:kas/trading-standalone.yml -c "bitbake trading-standalone-image -c populate_sdk"
ls build/tmp/deploy/sdk/
```

<!-- OUTPUT: ls build/tmp/deploy/sdk/ -->

Katalog zawiera instalator z rozszerzeniem `.sh`.

W katalogu repozytorium otwórz czystą powłokę. Wybierz z listy dokładnie jeden instalator ARM64. Wczytaj środowisko tylko w tej powłoce. Natywny sysroot zawiera narzędzia wykonywane na hoście, a docelowy nagłówki i biblioteki zgodne z gościem.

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

Szukaj pliku ELF dla AArch64 i ścieżek libcurl w docelowym sysroot. Jeśli brakuje pliku narzędziowego CMake, dopisz `TOOLCHAIN_HOST_TASK:append = " nativesdk-cmake"` do konfiguracji SDK. Gdy brakuje nagłówków, dodaj pakiet z [lekcji 8](../02-service/08-packages.md) do `TOOLCHAIN_TARGET_TASK:append`. Wygeneruj i zainstaluj SDK ponownie, a następnie ponów próbę w czystym katalogu budowania.

## Sprawdzenie

```bash
file build-sdk-arm64/quote-collector
```

Sprawdź, czy plik ELF jest dla AArch64.

## Pułapki

Nie używaj cache CMake z kompilacji natywnej. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](17-devtool.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](19-sbom.md)
