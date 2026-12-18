SUMMARY = "Graphics test"
LICENSE = "CLOSED"

S = "${UNPACKDIR}"

SRC_URI = "file://gfxtest.c file://gfxtest.sh"

inherit update-rc.d

INITSCRIPT_NAME = "gfxtest"
INITSCRIPT_PARAMS = "start 01 S ."

do_compile() {
    ${CC} ${CFLAGS} ${LDFLAGS} gfxtest.c -o gfxtest
}

do_install() {
    install -d ${D}${bindir}
    install -m 755 gfxtest ${D}${bindir}/gfxtest

    install -d ${D}${sysconfdir}/init.d
    install -m 755 ${UNPACKDIR}/gfxtest.sh ${D}${sysconfdir}/init.d/gfxtest
}