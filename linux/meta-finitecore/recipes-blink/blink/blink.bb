SUMMARY = "ACT LED blink demo"
LICENSE = "CLOSED"

SRC_URI = "file://blink"

inherit update-rc.d

INITSCRIPT_NAME = "blink"
INITSCRIPT_PARAMS = "start 01 S ."

do_install() {
    install -d ${D}${sysconfdir}/init.d

    install -m 755 ${UNPACKDIR}/blink \
        ${D}${sysconfdir}/init.d/blink
}

FILES:${PN} += "${sysconfdir}/init.d/blink"