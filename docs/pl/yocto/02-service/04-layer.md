# M2.01. Własna warstwa: `create-layer` i `layer.conf`

Utworzymy próbną warstwę i sprawdzimy, skąd BitBake wie, gdzie szukać naszych receptur. Trzymamy je osobno, żeby przy aktualizacji OE-Core i Poky nie trzeba było scalać zmian z naszymi poprawkami.

Sprawdź stan drzewa roboczego. Jeśli pierwsze polecenie nic nie wypisze, przejdź do tagu M2:

```bash
git status --short
git switch --detach m2-service
```

Porównaj konfigurację z M1. Teraz w `kas.yml` mamy włączoną warstwę `meta-przestaw`, a do zbudowania wybraliśmy obraz `przestaw-image`.

## Tworzenie warstwy przez `bitbake-layers`

Utwórz warstwę próbną i wyświetl listę jej plików:

```bash
kas shell kas.yml -c "bitbake-layers create-layer ../meta-demo && find ../meta-demo -type f"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-layers create-layer ../meta-demo && find ../meta-demo -type f" -->

W `meta-demo/` znajdziesz konfigurację warstwy `conf/layer.conf`, plik licencji, README i przykładową recepturę.

Porównaj tę warstwę z `meta-przestaw`, a potem usuń tylko warstwę próbną:

```bash
rm -r meta-demo
```

## Warstwa `meta-przestaw`

Zobacz, skąd BitBake wie, które pliki należą do naszej warstwy. Oto zawartość `meta-przestaw/conf/layer.conf`:

```bitbake
# BitBake szuka konfiguracji i klas w katalogach z BBPATH.
BBPATH .= ":${LAYERDIR}"

# Wzorce obejmują receptury i ich rozszerzenia.
BBFILES += "${LAYERDIR}/recipes-*/*/*.bb \
            ${LAYERDIR}/recipes-*/*/*.bbappend"

BBFILE_COLLECTIONS += "przestaw"
BBFILE_PATTERN_przestaw = "^${LAYERDIR}/"
BBFILE_PRIORITY_przestaw = "6"

LAYERDEPENDS_przestaw = "core"
LAYERSERIES_COMPAT_przestaw = "wrynose"
```

| Linia | Znaczenie |
| --- | --- |
| `BBPATH` | BitBake szuka w tej warstwie plików z `conf/` i `classes/`. |
| `BBFILES` | Wzorce ścieżek do receptur i ich rozszerzeń, które BitBake ma wczytać. |
| `BBFILE_COLLECTIONS` | Nazwa warstwy używana w pozostałych zmiennych. |
| `BBFILE_PRIORITY_przestaw` | Jeśli dwie warstwy zawierają tę samą recepturę, pierwszeństwo ma warstwa z wyższym priorytetem. |
| `LAYERDEPENDS_przestaw` | Warstwa wymaga OE-Core (`core`). |
| `LAYERSERIES_COMPAT_przestaw` | Warstwa deklaruje zgodność z serią wydań Wrynose. |

Sama konfiguracja warstwy nie wystarczy. Listę aktywnych warstw kas zapisuje w `bblayers.conf` przy każdym uruchomieniu, więc nadpisze zmiany wprowadzone przez `bitbake-layers add-layer`. Żeby dodać warstwę na stałe, wpisz ją w sekcji `repos:` w konfiguracji kas.

Wypisz aktywne warstwy:

```bash
kas shell kas.yml -c "bitbake-layers show-layers"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-layers show-layers" -->

Obok `meta`, `meta-poky` i `meta-yocto-bsp` powinna się pojawić nasza warstwa `meta-przestaw` z priorytetem 6. BitBake może już odczytać z niej recepturę odbiornika, którą za chwilę zbudujemy.

**Buildroot (pomiń w Yocto)**

W Buildroocie rolę warstwy pełni drzewo zewnętrzne (external tree). Jego nazwę podajemy w pliku `buildroot-external/external.desc`:

```text
name: PRZESTAW
```

`external.mk` dołącza wszystkie pliki `package/*/*.mk`, a `Config.in` dodaje menu pakietów. Buildroot nie stosuje priorytetów warstw, więc pakietem z drzewa zewnętrznego nie zastąpisz pakietu z samego Buildroota.

---

[Poprzednia](../01-foundations/milestone.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](05-receiver.md)
