# 8. Zależności, `PACKAGECONFIG`, pakiety `-dev` i `-dbg`

**Cel:** Ustalisz, który pakiet dostarcza plik.

**Czas:** [analiza pakietów](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [7. systemd](07-systemd.md)

## Kroki

Program potrzebuje bibliotek w czasie budowania i w czasie działania.
W Yocto to dwie osobne listy.

| Zmienna | Znaczenie | Przykład |
| --- | --- | --- |
| `DEPENDS` | Czas budowania. Nagłówki i biblioteki tych receptur są w sysroocie receptury. | `DEPENDS = "curl"` |
| `RDEPENDS:${PN}` | Czas działania. Te pakiety instalują się razem z pakietem. | `RDEPENDS:${PN} = "ca-certificates"` |

Podczas `do_package` BitBake odczytuje wpisy `NEEDED` z plików ELF i dodaje zależności od pakietów z bibliotekami. Nie wywnioskuje stąd, jakie skrypty uruchomisz, które moduły zaimportuje Python ani skąd weźmiesz certyfikaty CA. Te zależności wpisz osobno.

### `PACKAGECONFIG`

`PACKAGECONFIG` włącza i wyłącza opcjonalne funkcje receptury.
`udp-listener` ma jedną taką funkcję:

```bitbake
PACKAGECONFIG ??= "${@bb.utils.filter('DISTRO_FEATURES', 'systemd', d)}"
PACKAGECONFIG[systemd] = "-DWITH_SYSTEMD=ON,-DWITH_SYSTEMD=OFF,systemd"
```

Pola `PACKAGECONFIG[nazwa]` rozdzielają przecinki:

1. opcja CMake, gdy funkcja jest włączona;
2. opcja CMake, gdy funkcja jest wyłączona;
3. zależność budowania dodawana po włączeniu (`DEPENDS`);
4. zależność czasu działania dodawana po włączeniu (`RDEPENDS`). Tutaj jest pusta.

`??=` ustawia słabą wartość domyślną. Domyślnie `systemd` jest włączone, gdy dystrybucja ma systemd.

Wyłącz funkcję na jeden build i obejrzyj skutek:

```bash
kas shell kas.yml -c "bitbake-getvar -r udp-listener PACKAGECONFIG && bitbake-getvar -r udp-listener --value DEPENDS"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar -r udp-listener PACKAGECONFIG && bitbake-getvar -r udp-listener --value DEPENDS" -->

Dodaj ten blok do `local_conf_header` w `kas.yml`, uruchom polecenie ponownie i porównaj:

```yaml
  no-sd-notify: |
    PACKAGECONFIG:remove:pn-udp-listener = "systemd"
```

`PACKAGECONFIG` nie zawiera już `systemd`, a `DEPENDS` nie zawiera `systemd`.
`bitbake-getvar` pokazuje też plik i linię, które ustawiły każdą wartość.
Po ćwiczeniu usuń blok.

Ten sam mechanizm steruje innymi recepturami.
Sprawdź, z jakimi funkcjami budowany jest `curl`:

```bash
kas shell kas.yml -c "bitbake-getvar -r curl PACKAGECONFIG"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar -r curl PACKAGECONFIG" -->

W recepturze `curl_8.19.0.bb` z OE-Core dla Wrynose lista `COMMON_PACKAGECONFIG` zawiera `openssl`. Sprawdź także wartość po rozwinięciu, bo dystrybucja może ją zmienić.

### Pakiety `-dev` i `-dbg`

Jedna receptura tworzy kilka pakietów. Dla receptury biblioteki zwykle są to:

| Pakiet | Zawartość |
| --- | --- |
| `${PN}` | programy i biblioteki współdzielone potrzebne w czasie działania |
| `${PN}-dev` | nagłówki, dowiązania `.so`, pliki `pkg-config` i CMake |
| `${PN}-dbg` | symbole debugowania oddzielone od programów |
| `${PN}-staticdev` | biblioteki statyczne |
| `${PN}-doc` | dokumentacja |

Kolejność w `PACKAGES` decyduje, który wzorzec `FILES` jako pierwszy przejmie plik z `${D}`. Instalacja biblioteki współdzielonej zwykle nie pociąga za sobą nagłówków. Zanim zapytasz o pakiety `curl`, zbuduj recepturę.

```bash
kas shell kas.yml -c "bitbake curl"
kas shell kas.yml -c "oe-pkgdata-util list-pkgs -p curl"
kas shell kas.yml -c "oe-pkgdata-util find-path /usr/include/curl/curl.h"
```

<!-- OUTPUT: kas shell kas.yml -c "oe-pkgdata-util list-pkgs -p curl" -->

Lista zawiera pakiet biblioteki oraz jego pakiety `-dev` i `-dbg`.
Pakiet `-dev` zawiera `curl/curl.h`.

Znajdź pakiet, który instaluje dany plik:

```bash
kas shell kas.yml -c "oe-pkgdata-util find-path /usr/bin/udp-listener"
```

<!-- OUTPUT: kas shell kas.yml -c "oe-pkgdata-util find-path /usr/bin/udp-listener" -->

Polecenia `oe-pkgdata-util` czytają dane pakietów. Najpierw zbuduj recepturę.

Aby dodać symbole debugowania albo nagłówki do obrazu deweloperskiego, użyj funkcji obrazu:

```bitbake
EXTRA_IMAGE_FEATURES += "dbg-pkgs dev-pkgs"
```

## Sprawdzenie

```bash
kas shell kas.yml -c "oe-pkgdata-util find-path /usr/bin/udp-listener"
```

Plik należy do pakietu udp-listener.

## Pułapki

Przed odczytem danych pakietu zbuduj recepturę. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](07-systemd.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](09-users.md)
