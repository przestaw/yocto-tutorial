# 4. Własna warstwa: `create-layer` i `layer.conf`

**Cel:** Odszukasz własną warstwę w konfiguracji BitBake.

**Czas:** [analiza warstwy](../index.md#pomiar-czasu) · bez budowania

**Wymaga:** [M1](../01-foundations/milestone.md)

## Kroki

Zacznij z czystym drzewem roboczym. Ten etap włącza `meta-przestaw` w `kas.yml` i wybiera `przestaw-image`. Porównaj go z M1 przed utworzeniem warstwy ćwiczeniowej.

```bash
git status --short
git switch --detach m2-service-pl
```

Receptury produktu należą do własnej warstwy.
Warstwa oddziela twoje zmiany od OE-Core i Poky.
Aktualizujesz warstwy upstream bez scalania w nich własnych poprawek.

### Tworzenie warstwy przez `bitbake-layers`

Utwórz warstwę próbną, żeby zobaczyć wygenerowane pliki:

```bash
kas shell kas.yml -c "bitbake-layers create-layer ../meta-demo && find ../meta-demo -type f"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-layers create-layer ../meta-demo && find ../meta-demo -type f" -->

`meta-demo/` zawiera `conf/layer.conf`, plik licencji, README i przykładową recepturę.

Po porównaniu z `meta-przestaw` usuń ją:

```bash
rm -r meta-demo
```

### Warstwa `meta-przestaw`

`meta-przestaw/conf/layer.conf` w repozytorium:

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
| `BBFILES` | Receptury i pliki append, które BitBake parsuje. |
| `BBFILE_COLLECTIONS` | Nazwa warstwy używana w pozostałych zmiennych. |
| `BBFILE_PRIORITY_przestaw` | Kolejność, gdy dwie warstwy dostarczają tę samą recepturę. Wygrywa wyższa liczba. |
| `LAYERDEPENDS_przestaw` | Warstwa wymaga OE-Core (`core`). |
| `LAYERSERIES_COMPAT_przestaw` | Warstwa deklaruje zgodność z serią wydań Wrynose. |

kas zapisuje `bblayers.conf` przy każdym uruchomieniu.
`bitbake-layers add-layer` zmienia ten plik tylko do następnego uruchomienia kas.
Aby dodać warstwę na stałe, dopisz ją do `repos:` w pliku kas.

Wypisz aktywne warstwy:

```bash
kas shell kas.yml -c "bitbake-layers show-layers"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-layers show-layers" -->

Lista zawiera `meta`, `meta-poky`, `meta-yocto-bsp` i `meta-przestaw` z priorytetem 6.

**Dla porównania: Buildroot (pomiń w Yocto).**
Rolę warstwy pełni drzewo zewnętrzne (external tree).
Plik `buildroot-external/external.desc` deklaruje jego nazwę:

```text
name: PRZESTAW
```

`external.mk` dołącza każdy `package/*/*.mk`, a `Config.in` dodaje menu pakietów.
Buildroot nie ma priorytetów warstw. Drzewo zewnętrzne nie zastąpi pakietu z samego Buildroota.

## Sprawdzenie

```bash
kas shell kas.yml -c "bitbake-layers show-layers"
```

Znajdź meta-przestaw i jej priorytet.

## Pułapki

Samo utworzenie warstwy jej nie aktywuje. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](../01-foundations/milestone.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](05-receiver.md)
