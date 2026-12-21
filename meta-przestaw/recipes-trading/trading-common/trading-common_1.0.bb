SUMMARY = "Shared group and FIFO for the trading screen"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = "file://trading.conf"
S = "${UNPACKDIR}"

inherit allarch useradd

USERADD_PACKAGES = "${PN}"
GROUPADD_PARAM:${PN} = "--system trading"

do_install() {
    install -d ${D}${nonarch_libdir}/tmpfiles.d
    install -m 0644 ${UNPACKDIR}/trading.conf ${D}${nonarch_libdir}/tmpfiles.d/trading.conf
}

FILES:${PN} += "${nonarch_libdir}/tmpfiles.d"
