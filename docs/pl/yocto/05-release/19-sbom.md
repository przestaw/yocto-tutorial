# M5.03. Manifesty, raporty licencji i SBOM

Wróć do terminala z kas, w którym nie wczytywałeś środowiska SDK. Sprawdzimy, które pakiety trafiły do obrazu, w jakich wersjach i na jakich licencjach. Posłużą nam do tego trzy rodzaje raportów:

| Raport | Zawartość |
| --- | --- |
| `*.manifest` obok obrazu | jedna linia na pakiet: nazwa, architektura, wersja |
| `license.manifest` | nazwa, wersja, receptura i licencja każdego pakietu w obrazie |
| dokumenty SPDX 3.0 | wykaz składników oprogramowania, czyli SBOM (software bill of materials), w formacie SPDX JSON |

Od wersji 6.0 Yocto zapisuje SBOM tylko w formacie SPDX 3.0. Nie generuje już dokumentów SPDX 2.2.

Znajdź raporty obrazu `trading-screen-image`:

```bash
find build/tmp/deploy -name 'trading-screen-image*manifest*'
find build/tmp/deploy/licenses -name license.manifest -path '*trading-screen-image*'
find build/tmp/deploy -name 'trading-screen-image*.spdx.json'
```

<!-- OUTPUT: find build/tmp/deploy -name 'trading-screen-image*manifest*' ... -->

SBOM obrazu znajdziesz w `tmp/deploy/images/MACHINE/`. Żeby wybrać właściwy manifest, nie musisz zgadywać znacznika czasu. Poniższa pętla odczytuje katalog i nazwę z metadanych osobno dla każdego wariantu obrazu na obu architekturach. Pętla czyta istniejące pliki, więc możesz porównać budowania z M3 i M4. Jeśli któregoś obrazu brakuje, zatrzyma się na nim. Żeby porównać jedno wydanie, najpierw zbuduj wszystkie cztery obrazy z tej samej rewizji.

```bash
(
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
)
```

<!-- OUTPUT: package lists from all four image manifests -->

W obu obrazach powinny się znaleźć `quote-screen` i `trading-common`. Różni je źródło notowań: tylko w `screen` są potrzebne `udp-listener` i `quote-generator`, a tylko w `standalone` jest potrzebny `quote-collector`.

Odszukaj teraz dokumenty SBOM dla tych obrazów.

```bash
find build/tmp/deploy/images -name 'trading-*.spdx.json'
```

Dopasuj raport do bieżącego obrazu i maszyny. W katalogu mogą pozostać starsze raporty.

## Zmiany między buildami: `buildhistory`

Żeby porównać kolejne wersje obrazu, włącz `buildhistory`. Po każdym zbudowaniu obrazu zapisze w repozytorium Git informacje o jego zawartości. Dopisz poniższy blok pod istniejącym kluczem `local_conf_header:` w `kas.yml`:

```yaml
  buildhistory: |
    INHERIT += "buildhistory"
    BUILDHISTORY_COMMIT = "1"
```

Zbuduj obraz, a po zmianie składu pakietów zbuduj go ponownie. Porównaj obie wersje:

```bash
kas shell kas.yml:kas/trading-screen.yml -c "buildhistory-diff"
```

<!-- OUTPUT: kas shell kas.yml:kas/trading-screen.yml -c "buildhistory-diff" -->

W raporcie szukaj dodanych i usuniętych pakietów oraz zmian ich rozmiaru lub wersji.

**Buildroot (pomiń w Yocto)**

W następnej lekcji zbudujemy ten sam produkt w Buildroocie. Tam `make legal-info` zapisuje w `output/legal-info/` manifest, teksty licencji i archiwa źródeł, a `make show-info` wypisuje dane pakietów w formacie JSON.

---

[Poprzednia](18-sdk.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](20-buildroot.md)
