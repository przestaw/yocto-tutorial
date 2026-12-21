# 5. Receptura odbiornika C++

**Cel:** Spakujesz odbiornik z użyciem CMake.

**Czas:** [pakowanie](../index.md#pomiar-czasu) · build licz osobno

**Wymaga:** [4. Własna warstwa: `create-layer` i `layer.conf`](04-layer.md)

## Kroki

BitBake nie wie, jak pobrać, zbudować i zainstalować `udp-listener`.
Te informacje daje receptura.

`udp-listener` to program C++20 budowany przez CMake.
Dołącza do grupy multicast `239.255.0.1` na porcie `5000`.
Dla każdego datagramu wypisuje linię z nadawcą, długością i treścią.

Receptura `meta-przestaw/recipes-apps/udp-listener/udp-listener_1.0.bb` w repozytorium:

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
| `udp-listener_1.0.bb` | Nazwa pliku daje nazwę pakietu (`PN`) i wersję (`PV`). |
| `SRC_URI` | Źródła. `file://` oznacza pliki obok receptury, w `files/`. |
| `S = "${UNPACKDIR}"` | Katalog źródeł. Pliki lokalne nie mają katalogu nadrzędnego, więc `S` to katalog rozpakowania. |
| `inherit cmake` | Dodaje kroki `do_configure`, `do_compile` i `do_install` dla CMake. |
| `inherit pkgconfig` | Dodaje `pkg-config` dla celu. Od 6.0 receptury, które wołają `pkg-config`, potrzebują tej klasy. |
| `inherit systemd` | Włącza w pakiecie unit z `SYSTEMD_SERVICE`. |
| `inherit useradd` | Tworzy użytkownika systemowego przy instalacji. Zobacz [lekcję 9](../02-service/09-users.md). |
| `do_install:append` | Działa po `do_install` z klasy `cmake`. |

`CMakeLists.txt` używa `GNUInstallDirs` i instaluje program do `${CMAKE_INSTALL_BINDIR}`.
Klasa `cmake` przekazuje ścieżki Yocto, więc program trafia do `/usr/bin`.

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

![Zadania receptury: fetch, unpack, configure, compile, install, package](../img/yocto-recipe-pipeline.svg)

Prześledź drogę `main.cpp`. `do_fetch` odnajduje plik, a `do_unpack` umieszcza go w `${S}`. CMake generuje drzewo budowania w `${B}`. `do_install` instaluje program pod `${D}`, a nie w `/usr/bin` hosta. `do_package` przypisuje pliki do pakietów. Dopiero `do_rootfs` receptury obrazu składa z pakietów system plików, który uruchomisz.

Zbuduj samą recepturę:

```bash
kas shell kas.yml -c "bitbake udp-listener"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake udp-listener" (last lines) -->

Build kończy się bez linii `ERROR:`.
Sprawdź pliki w pakiecie:

```bash
kas shell kas.yml -c "oe-pkgdata-util list-pkg-files udp-listener"
```

<!-- OUTPUT: kas shell kas.yml -c "oe-pkgdata-util list-pkg-files udp-listener" -->

Lista zawiera `/usr/bin/udp-listener` i `udp-listener.service` w katalogu unitów systemd.

Znajdź katalog roboczy i logi zadań:

```bash
kas shell kas.yml -c "bitbake-getvar -r udp-listener --value WORKDIR"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar -r udp-listener --value WORKDIR" -->

Pliki `temp/log.do_compile` i `temp/run.do_compile` w tym katalogu pokazują dokładne polecenia kompilacji.

**Dla porównania: Buildroot (pomiń w Yocto).**
`buildroot-external/package/udp-listener/udp-listener.mk` buduje ten sam katalog `files/`:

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

`$(eval $(cmake-package))` pełni rolę `inherit cmake`.
Buildroot instaluje pliki wprost do jednego wspólnego katalogu `output/target/`.
Yocto instaluje każdą recepturę do osobnego `${D}`, a potem dzieli pliki na pakiety.

## Sprawdzenie

```bash
kas shell kas.yml -c "oe-pkgdata-util list-pkg-files udp-listener"
```

Pakiet zawiera /usr/bin/udp-listener.

## Pułapki

Udana kompilacja nie instaluje programu. [Typowe błędy](../05-release/21-errors.md).

---

[Poprzednia](04-layer.md) · [Moduł](index.md) · [Mapa kursu](../index.md) · [Następna](06-licenses.md)
