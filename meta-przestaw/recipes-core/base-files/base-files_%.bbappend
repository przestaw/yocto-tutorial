FILESEXTRAPATHS:prepend:przestaw := "${THISDIR}/files:"

SRC_URI:append:przestaw = " file://issue"

do_install:append:przestaw() {
    install -m 0644 ${UNPACKDIR}/issue ${D}${sysconfdir}/issue
}
