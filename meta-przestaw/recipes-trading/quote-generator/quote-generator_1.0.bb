SUMMARY = "Offline test quote generator (UDP multicast)"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
    file://quote-generator.py \
    file://quote-generator.service \
"
S = "${UNPACKDIR}"

inherit allarch systemd

SYSTEMD_SERVICE:${PN} = "quote-generator.service"

do_install() {
    install -d ${D}${bindir} ${D}${systemd_system_unitdir}
    install -m 0755 ${UNPACKDIR}/quote-generator.py ${D}${bindir}/quote-generator
    install -m 0644 ${UNPACKDIR}/quote-generator.service ${D}${systemd_system_unitdir}/
}

RDEPENDS:${PN} = "python3-core python3-io python3-math"
