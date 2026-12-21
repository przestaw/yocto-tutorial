# 5. A recipe for the C++ receiver

**Goal:** Package the receiver with CMake.

**Time:** [packaging](../index.md#timing) · time the build separately

**Requires:** [4. Your layer: `create-layer` and `layer.conf`](04-layer.md)

## Steps

BitBake does not know how to fetch, build and install `udp-listener`.
A recipe gives that information.

`udp-listener` is a C++20 program built with CMake.
It joins the multicast group `239.255.0.1` on port `5000`.
For every datagram, it prints a line with the sender, the length and the payload.

The recipe `meta-przestaw/recipes-apps/udp-listener/udp-listener_1.0.bb` in the repository:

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

| Element | Meaning |
| --- | --- |
| `udp-listener_1.0.bb` | The file name gives the package name (`PN`) and version (`PV`). |
| `SRC_URI` | Sources. `file://` searches `FILESPATH`, here the adjacent `files/` directory. |
| `S = "${UNPACKDIR}"` | The source directory. Local files have no top directory, so `S` is the unpack directory. |
| `inherit cmake` | Adds the `do_configure`, `do_compile` and `do_install` steps for CMake. |
| `inherit pkgconfig` | Adds `pkg-config` for the target. Since 6.0, recipes that call `pkg-config` need this class. |
| `inherit systemd` | Enables the unit from `SYSTEMD_SERVICE` in the package. |
| `inherit useradd` | Creates the system user at install time. See [lesson 9](../02-service/09-users.md). |
| `do_install:append` | Runs after the `do_install` from the `cmake` class. |

`CMakeLists.txt` uses `GNUInstallDirs` and installs the binary to `${CMAKE_INSTALL_BINDIR}`.
The `cmake` class passes the Yocto paths, so the binary lands in `/usr/bin`.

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

![Recipe tasks: fetch, unpack, configure, compile, install, package](../img/yocto-recipe-pipeline.svg)

Follow `main.cpp` through the build. `do_fetch` locates the file and `do_unpack` puts it in `${S}`. CMake generates a build tree in `${B}`. `do_install` stages the executable under `${D}`, not in the host’s `/usr/bin`. `do_package` assigns those staged files to packages. Only the image’s `do_rootfs` combines packages into the filesystem you boot.

Build only the recipe:

```bash
kas shell kas.yml -c "bitbake udp-listener"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake udp-listener" (last lines) -->

The build ends without `ERROR:` lines.
Check the files in the package:

```bash
kas shell kas.yml -c "oe-pkgdata-util list-pkg-files udp-listener"
```

<!-- OUTPUT: kas shell kas.yml -c "oe-pkgdata-util list-pkg-files udp-listener" -->

The list contains `/usr/bin/udp-listener` and `udp-listener.service` under the systemd unit directory.

Find the work directory and the task logs:

```bash
kas shell kas.yml -c "bitbake-getvar -r udp-listener --value WORKDIR"
```

<!-- OUTPUT: kas shell kas.yml -c "bitbake-getvar -r udp-listener --value WORKDIR" -->

`temp/log.do_compile` and `temp/run.do_compile` in that directory show the exact compile commands.

**Buildroot comparison (not a Yocto step).**
`buildroot-external/package/udp-listener/udp-listener.mk` builds the same `files/` directory:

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

`$(eval $(cmake-package))` plays the role of `inherit cmake`.
Buildroot installs files straight into one shared `output/target/` directory.
Yocto installs every recipe into its own `${D}` and then splits the files into packages.

## Check

```bash
kas shell kas.yml -c "oe-pkgdata-util list-pkg-files udp-listener"
```

The package owns /usr/bin/udp-listener.

## Pitfalls

A successful compile does not install a binary. [Common errors](../05-release/21-errors.md).

---

[Previous](04-layer.md) · [Module](index.md) · [Course map](../index.md) · [Next](06-licenses.md)
