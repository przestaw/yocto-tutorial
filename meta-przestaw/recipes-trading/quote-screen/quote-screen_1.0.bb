SUMMARY = "Terminal screen for trading quotes"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = "file://quote-screen.py file://quotes.py"
S = "${UNPACKDIR}"

inherit allarch

do_install() {
    install -d ${D}${bindir} ${D}${datadir}/quote-screen
    install -m 0644 ${UNPACKDIR}/*.py ${D}${datadir}/quote-screen/
    printf '%s\n' '#!/bin/sh' 'exec /usr/bin/python3 /usr/share/quote-screen/quote-screen.py "$@"' > ${D}${bindir}/quote-screen
    chmod 0755 ${D}${bindir}/quote-screen
}

RDEPENDS:${PN} = "python3-core trading-common"
