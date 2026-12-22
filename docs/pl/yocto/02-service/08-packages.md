# M2.05. Zależności, `PACKAGECONFIG`, pakiety `-dev` i `-dbg`

Przy kompilacji potrzebujemy nagłówków biblioteki, ale w działającym systemie wystarczy sama biblioteka. Sprawdźmy, jak w Yocto rozróżniamy te dwa rodzaje zależności.

| Zmienna | Znaczenie | Przykład |
| --- | --- | --- |
| `DEPENDS` | Wymienia receptury, które dostarczają nagłówki i biblioteki do katalogu używanego przy budowaniu programu (sysroot). | `DEPENDS = "curl"` |
| `RDEPENDS:${PN}` | Wymienia pakiety, które trzeba zainstalować razem z pakietem programu. | `RDEPENDS:${PN} = "ca-certificates"` |

Część zależności BitBake wykrywa sam. Podczas `do_package` odczytuje wpisy `NEEDED` z plików ELF i dodaje zależności od pakietów dostarczających wskazane biblioteki. Z tych wpisów nie dowie się jednak, jakie skrypty uruchamia program, które moduły importuje Python ani z jakich certyfikatów CA korzysta aplikacja. Te zależności wpisz osobno.

## `PACKAGECONFIG`

Jeśli tylko jedna funkcja programu wymaga biblioteki, możemy powiązać tę zależność z opcją w `PACKAGECONFIG`. W recepturze `udp-listener` taką funkcją jest zgłaszanie gotowości do systemd:

```bitbake
PACKAGECONFIG ??= "${@bb.utils.filter('DISTRO_FEATURES', 'systemd', d)}"
PACKAGECONFIG[systemd] = "-DWITH_SYSTEMD=ON,-DWITH_SYSTEMD=OFF,systemd"
```

Przecinki w `PACKAGECONFIG[nazwa]` oddzielają kolejne pola:

1. opcja CMake, gdy funkcja jest włączona;
2. opcja CMake, gdy funkcja jest wyłączona;
3. zależność potrzebna do zbudowania programu z tą funkcją (`DEPENDS`);
4. zależność potrzebna do działania programu z tą funkcją (`RDEPENDS`). W tym przykładzie pomijamy to pole.

Operator `??=` ustawia tzw. słabą wartość domyślną, którą można nadpisać. Tutaj funkcja `systemd` jest domyślnie włączona, jeśli dystrybucja korzysta z systemd.

Zanim wyłączysz tę funkcję, sprawdź listę włączonych funkcji i zależności potrzebnych do zbudowania odbiornika:

```bash
kas shell kas.yml -c "bitbake-getvar -r udp-listener PACKAGECONFIG && bitbake-getvar -r udp-listener --value DEPENDS"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar -r udp-listener PACKAGECONFIG && bitbake-getvar -r udp-listener --value DEPENDS" -->

Na obu listach powinno być widać systemd. Dodaj poniższy blok do `local_conf_header` w `kas.yml`, ponownie wykonaj polecenie i porównaj wyniki:

```yaml
  no-sd-notify: |
    PACKAGECONFIG:remove:pn-udp-listener = "systemd"
```

Teraz z `PACKAGECONFIG` znika funkcja `systemd`, a z `DEPENDS` zależność od `systemd`. Dla pierwszej zmiennej `bitbake-getvar` pokazuje też, w którym pliku i wierszu ustawiono jej wartość. Po ćwiczeniu usuń dodany blok.

Sprawdź w ten sam sposób, jakie funkcje ma włączone `curl`:

```bash
kas shell kas.yml -c "bitbake-getvar -r curl PACKAGECONFIG"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar -r curl PACKAGECONFIG" -->

W recepturze `curl_8.19.0.bb` z OE-Core dla Wrynose lista `COMMON_PACKAGECONFIG` zawiera `openssl`. Poszukaj tej opcji w końcowej wartości zmiennej, bo dystrybucja może zmienić ustawienia z receptury.

## Pakiety `-dev` i `-dbg`

Jedna receptura tworzy kilka pakietów. Dla receptury biblioteki zwykle są to:

| Pakiet | Zawartość |
| --- | --- |
| `${PN}` | programy i biblioteki współdzielone potrzebne w czasie działania |
| `${PN}-dev` | nagłówki, dowiązania `.so`, pliki `pkg-config` i CMake |
| `${PN}-dbg` | symbole debugowania oddzielone od programów |
| `${PN}-staticdev` | biblioteki statyczne |
| `${PN}-doc` | dokumentacja |

BitBake sprawdza pakiety w kolejności podanej w `PACKAGES`. Plik z katalogu instalacji trafia do pierwszego pakietu, którego wzorzec `FILES` pasuje do ścieżki pliku w `${D}`. Ponieważ nagłówki zwykle trafiają do osobnego pakietu, instalacja biblioteki współdzielonej nie oznacza jeszcze, że znajdziesz je w obrazie.

Najpierw zbuduj `curl`, bo dopiero wtedy będą dostępne dane o pakietach. Wypisz pakiety i sprawdź, do którego trafił nagłówek:

```bash
kas shell kas.yml -c "bitbake curl"
kas shell kas.yml -c "oe-pkgdata-util list-pkgs -p curl"
kas shell kas.yml -c "oe-pkgdata-util find-path /usr/include/curl/curl.h"
```

<!-- OUTPUT: kas shell kas.yml -c "oe-pkgdata-util list-pkgs -p curl" -->

Obok pakietu z biblioteką zobaczysz pakiety `-dev` i `-dbg`. Ostatnie polecenie pokaże, że to pakiet `-dev` zawiera `curl/curl.h`.

Tak samo sprawdź, z którego pakietu pochodzi program odbiornika:

```bash
kas shell kas.yml -c "oe-pkgdata-util find-path /usr/bin/udp-listener"
```

<!-- OUTPUT: kas shell kas.yml -c "oe-pkgdata-util find-path /usr/bin/udp-listener" -->

Plik należy do pakietu `udp-listener`. Jego recepturę zbudowaliśmy już w M2.02, więc `oe-pkgdata-util` ma potrzebne dane.

Jeśli w obrazie deweloperskim potrzebujesz też symboli debugowania i nagłówków, możesz dołączyć odpowiednie pakiety za pomocą dwóch funkcji obrazu:

```bitbake
EXTRA_IMAGE_FEATURES += "dbg-pkgs dev-pkgs"
```

Sam pakiet to nie wszystko: usługa potrzebuje jeszcze konta, na którym będzie działać. Tym zajmiemy się w następnej lekcji.

---

[Poprzednia](07-systemd.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](09-users.md)
