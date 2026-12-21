SUMMARY = "HTTPS quote collector (C++20, libcurl)"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
    file://CMakeLists.txt \
    file://fifo.hpp file://lab.pem file://main.cpp \
    file://quote-collector.service \
    file://quote-collector.default \
"
S = "${UNPACKDIR}"

inherit cmake pkgconfig systemd

DEPENDS = "curl"

SYSTEMD_SERVICE:${PN} = "quote-collector.service"

do_install:append() {
    install -d ${D}${systemd_system_unitdir} ${D}${sysconfdir}/default
    install -m 0644 ${UNPACKDIR}/lab.pem ${D}${sysconfdir}/quote-lab.pem
    install -m 0644 ${UNPACKDIR}/quote-collector.service ${D}${systemd_system_unitdir}/
    install -m 0644 ${UNPACKDIR}/quote-collector.default ${D}${sysconfdir}/default/quote-collector
}

RDEPENDS:${PN} = "ca-certificates trading-common"
