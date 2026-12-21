SUMMARY = "UDP multicast packet logger service"
DESCRIPTION = "Minimal C++20 daemon that joins a UDP multicast group and logs received packets."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=453bc82b5f57c4beb94be303b01063cc"

SRC_URI = " \
    file://CMakeLists.txt \
    file://LICENSE \
    file://fifo.hpp \
    file://main.cpp \
    file://udp-listener.service \
"

S = "${UNPACKDIR}"

inherit cmake pkgconfig systemd useradd

PACKAGECONFIG ??= "${@bb.utils.filter('DISTRO_FEATURES', 'systemd', d)}"
PACKAGECONFIG[systemd] = "-DWITH_SYSTEMD=ON,-DWITH_SYSTEMD=OFF,systemd"

USERADD_PACKAGES = "${PN}"
USERADD_PARAM:${PN} = "--system --no-create-home --shell /sbin/nologin --user-group udp-listener"

# The target needs the FIFO at boot, not in the build sysroot.
RDEPENDS:${PN} += "trading-common"

SYSTEMD_SERVICE:${PN} = "udp-listener.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

do_install:append() {
    if ${@bb.utils.contains('DISTRO_FEATURES', 'systemd', 'true', 'false', d)}; then
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${UNPACKDIR}/udp-listener.service \
            ${D}${systemd_system_unitdir}/udp-listener.service
    fi
}
