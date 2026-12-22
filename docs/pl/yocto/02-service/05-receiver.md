# M2.02. Receptura odbiornika C++

Zbudujemy pakiet `udp-listener` i sprawdzimy, jakie pliki do niego trafiły. Z receptury BitBake dowie się, skąd wziąć źródła, jak zbudować program i gdzie go zainstalować.

`udp-listener` to program w C++20, który budujemy za pomocą CMake. Odbiornik dołącza do grupy multicast `239.255.0.1` i nasłuchuje na porcie `5000`. Dla każdego datagramu wypisuje w jednym wierszu adres nadawcy, liczbę odczytanych bajtów i treść. Na tym etapie czyta najwyżej 2048 bajtów z jednego datagramu.

Otwórz recepturę `meta-przestaw/recipes-apps/udp-listener/udp-listener_1.0.bb`. Zacznij od listy plików źródłowych i klas, z których korzysta receptura:

```bitbake
SUMMARY = "UDP multicast packet logger service"
DESCRIPTION = "Minimal C++20 daemon that joins a UDP multicast group and logs received packets."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=453bc82b5f57c4beb94be303b01063cc"

SRC_URI = " \
    file://CMakeLists.txt \
    file://LICENSE \
    file://main.cpp \
    file://udp-listener.service \
"

S = "${UNPACKDIR}"

inherit cmake pkgconfig systemd useradd

PACKAGECONFIG ??= "${@bb.utils.filter('DISTRO_FEATURES', 'systemd', d)}"
PACKAGECONFIG[systemd] = "-DWITH_SYSTEMD=ON,-DWITH_SYSTEMD=OFF,systemd"

USERADD_PACKAGES = "${PN}"
USERADD_PARAM:${PN} = "--system --no-create-home --shell /sbin/nologin --user-group udp-listener"

SYSTEMD_SERVICE:${PN} = "udp-listener.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

do_install:append() {
    if ${@bb.utils.contains('DISTRO_FEATURES', 'systemd', 'true', 'false', d)}; then
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${UNPACKDIR}/udp-listener.service \
            ${D}${systemd_system_unitdir}/udp-listener.service
    fi
}
```

| Element | Znaczenie |
| --- | --- |
| `udp-listener_1.0.bb` | Z nazwy pliku BitBake odczytuje nazwę pakietu (`PN`) i wersję (`PV`). |
| `SRC_URI` | Dla wpisów z `file://` BitBake szuka plików lokalnie. Tutaj znajdzie je w katalogu `files/` obok receptury. |
| `S = "${UNPACKDIR}"` | Pliki źródłowe trafiają bezpośrednio do katalogu rozpakowania, więc to na niego wskazuje `S`. |
| `inherit cmake` | Definiuje zadania `do_configure`, `do_compile` i `do_install` dla projektu CMake. |
| `inherit pkgconfig` | Udostępnia `pkg-config` dla systemu docelowego. Od wersji 6.0 Yocto receptury wywołujące `pkg-config` wymagają tej klasy. |
| `inherit systemd` | Włącza unit wskazany w `SYSTEMD_SERVICE`. |
| `inherit useradd` | Tworzy użytkownika systemowego przy instalacji. Zobacz [lekcję M2.06](../02-service/09-users.md). |
| `do_install:append` | Po wykonaniu `do_install` z klasy `cmake` instaluje jeszcze plik unitu, jeśli dystrybucja korzysta z systemd. |

W `CMakeLists.txt` korzystamy z modułu `GNUInstallDirs`, więc zamiast wpisywać ścieżkę na stałe, podajemy `${CMAKE_INSTALL_BINDIR}`. Klasa `cmake` przekazuje do CMake ścieżki Yocto. W naszym obrazie program znajdzie się w `/usr/bin`.

```cmake
cmake_minimum_required(VERSION 3.16)
project(udp-listener VERSION 1.0 LANGUAGES CXX)

include(GNUInstallDirs)

option(WITH_SYSTEMD "Enable sd_notify support via libsystemd" OFF)

add_executable(udp-listener main.cpp)
target_compile_features(udp-listener PRIVATE cxx_std_20)
target_compile_options(udp-listener PRIVATE -Wall -Wextra -Wpedantic)

if(WITH_SYSTEMD)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SYSTEMD REQUIRED IMPORTED_TARGET libsystemd)
    target_link_libraries(udp-listener PRIVATE PkgConfig::SYSTEMD)
    target_compile_definitions(udp-listener PRIVATE WITH_SYSTEMD=1)
endif()

install(TARGETS udp-listener RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
```

![Zadania receptury: fetch, unpack, configure, compile, install, package](../img/yocto-recipe-pipeline-pl.svg)

Prześledźmy, co dzieje się z `main.cpp`. Zadanie `do_fetch` odnajduje plik, a `do_unpack` umieszcza go w `${S}`. CMake przygotowuje do kompilacji osobny katalog `${B}`.

Po kompilacji `do_install` instaluje program w drzewie katalogów pod `${D}`, a nie w `/usr/bin` na hoście. Następnie `do_package` przypisuje pliki do pakietów. Dopiero zadanie `do_rootfs` z receptury obrazu składa z tych pakietów system plików.

Zbuduj samą recepturę:

```bash
kas shell kas.yml -c "bitbake udp-listener"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake udp-listener" (last lines) -->

Jeśli budowanie zakończyło się bez komunikatów `ERROR:`, sprawdź zawartość pakietu:

```bash
kas shell kas.yml -c "oe-pkgdata-util list-pkg-files udp-listener"
```

<!-- OUTPUT: kas shell kas.yml -c "oe-pkgdata-util list-pkg-files udp-listener" -->

Na liście odszukaj program `/usr/bin/udp-listener` oraz plik `udp-listener.service` w katalogu unitów systemd.

Żeby sprawdzić, jak przebiegła kompilacja, odczytaj ścieżkę do katalogu roboczego receptury:

```bash
kas shell kas.yml -c "bitbake-getvar -r udp-listener --value WORKDIR"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar -r udp-listener --value WORKDIR" -->

W tym katalogu znajdziesz log `temp/log.do_compile` i skrypt `temp/run.do_compile`. Zajrzyj do nich, żeby zobaczyć, jakie polecenia wykonał BitBake.

Wróćmy jeszcze na początek receptury: oprócz nazwy licencji jest tam suma kontrolna jej tekstu. W następnej lekcji zobaczymy, po co BitBake potrzebuje obu.

**Buildroot (pomiń w Yocto)**

W Buildroocie plik `buildroot-external/package/udp-listener/udp-listener.mk` wskazuje ten sam katalog ze źródłami `files/`:

```make
UDP_LISTENER_VERSION = 1.0
UDP_LISTENER_SITE = $(BR2_EXTERNAL_PRZESTAW_PATH)/../meta-przestaw/recipes-apps/udp-listener/files
UDP_LISTENER_SITE_METHOD = local
UDP_LISTENER_LICENSE = MIT
UDP_LISTENER_LICENSE_FILES = LICENSE

ifeq ($(BR2_PACKAGE_SYSTEMD),y)
UDP_LISTENER_DEPENDENCIES += systemd
UDP_LISTENER_CONF_OPTS += -DWITH_SYSTEMD=ON
else
UDP_LISTENER_CONF_OPTS += -DWITH_SYSTEMD=OFF
endif

define UDP_LISTENER_USERS
	udp-listener -1 udp-listener -1 * - /sbin/nologin - UDP multicast logger
endef

define UDP_LISTENER_INSTALL_INIT_SYSTEMD
	$(INSTALL) -D -m 0644 $(@D)/udp-listener.service \
		$(TARGET_DIR)/usr/lib/systemd/system/udp-listener.service
endef

$(eval $(cmake-package))
```

`$(eval $(cmake-package))` pełni rolę `inherit cmake`. Różnica pojawia się przy instalacji: Buildroot umieszcza pliki we wspólnym katalogu `output/target/`, a Yocto przeznacza dla każdej receptury osobny katalog `${D}` i dopiero potem dzieli pliki na pakiety.

---

[Poprzednia](04-layer.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](06-licenses.md)
