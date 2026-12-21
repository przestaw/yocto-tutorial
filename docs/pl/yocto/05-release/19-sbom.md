# 19. Manifesty, raporty licencji i SBOM

**Cel:** Powiążesz listę pakietów i raport SPDX z obrazem.

**Czas:** [porównanie manifestów](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [18. SDK dla programistów aplikacji](18-sdk.md)

## Kroki

Musisz wiedzieć dokładnie, co jest w obrazie: pakiety, wersje i licencje.
O tę listę pyta klient albo audytor.

Yocto zapisuje dla każdego obrazu trzy rodzaje raportów:

| Raport | Zawartość |
| --- | --- |
| `*.manifest` obok obrazu | jedna linia na pakiet: nazwa, architektura, wersja |
| `license.manifest` | pakiet, wersja, receptura i licencja każdego pakietu w obrazie |
| dokumenty SPDX 3.0 | SBOM (software bill of materials) w formacie SPDX JSON |

Od 6.0 Yocto zapisuje tylko SPDX 3.0. Wyjście SPDX 2.2 zostało usunięte.

Znajdź raporty obrazu `trading-screen-image`:

```bash
find build/tmp/deploy -name 'trading-screen-image*manifest*'
find build/tmp/deploy/licenses -name license.manifest -path '*trading-screen-image*'
find build/tmp/deploy -name 'trading-screen-image*.spdx.json'
```

<!-- OUTPUT: find build/tmp/deploy -name 'trading-screen-image*manifest*' ... -->

SBOM obrazu znajdziesz w `tmp/deploy/images/MACHINE/`. Nazwę manifestu odczytaj z metadanych zamiast zgadywać znacznik czasu.

Dla każdego wariantu sprawdź manifest z właściwego buildu.

```bash
for machine in qemux86-64 qemuarm64; do
  cfg=kas.yml
  if [ "$machine" = qemuarm64 ]; then cfg=kas-qemuarm64.yml; fi
  for variant in screen standalone; do
    image="trading-$variant-image"
    kas shell "$cfg:kas/trading-$variant.yml" -c "
      dir=\$(bitbake-getvar -r $image --value DEPLOY_DIR_IMAGE) &&
      name=\$(bitbake-getvar -r $image --value IMAGE_LINK_NAME) &&
      grep -E '^(udp-listener|quote-generator|quote-collector|quote-screen|trading-common) ' \"\$dir/\$name.manifest\"" || exit 1
  done
done

```

<!-- OUTPUT: package lists from all four image manifests -->

Oba obrazy wymagają `quote-screen` i `trading-common`. Tylko `screen` potrzebuje `udp-listener` i `quote-generator`. Tylko `standalone` potrzebuje `quote-collector`.

### Zmiany między buildami: `buildhistory`

`buildhistory` zapisuje zawartość obrazu w repozytorium Git po każdym buildzie.
Dodaj go do `local_conf_header`:

```yaml
local_conf_header:
  buildhistory: |
    INHERIT += "buildhistory"
    BUILDHISTORY_COMMIT = "1"
```

Po dwóch buildach porównaj je:

```bash
kas shell kas.yml:kas/trading-screen.yml -c "buildhistory-diff"
```

<!-- OUTPUT: kas shell kas.yml:kas/trading-screen.yml -c "buildhistory-diff" -->

Wynik wymienia dodane i usunięte pakiety oraz zmiany ich rozmiaru albo wersji.

**Dla porównania: Buildroot (pomiń w Yocto).**
`make legal-info` zapisuje w `output/legal-info/` manifest, teksty licencji i archiwa źródeł.
`make show-info` wypisuje dane pakietów w formacie JSON.

## Sprawdzenie

```bash
find build/tmp/deploy/images -name 'trading-*.spdx.json'
```

Znajdź raport dla wybranej maszyny i obrazu.

## Pułapki

Po przebudowie może zostać stary raport. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](18-sdk.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](20-buildroot.md)
