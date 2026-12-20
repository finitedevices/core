SUMMARY = "Arimo font"
LICENSE = "OFL-1.1"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/OFL-1.1;md5=fac3a519e5e9eb96316656e0ca4f2b90"

inherit fontcache

S = "${UNPACKDIR}"

SRC_URI = " \
    file://Arimo-VariableFont_wght.ttf \
    file://Arimo-Italic-VariableFont_wght.ttf \
"

do_install() {
    install -d ${D}${datadir}/fonts/truetype/arimo
    install -m 644 ${S}/*.ttf ${D}${datadir}/fonts/truetype/arimo/
}

FILES:${PN} = "${datadir}/fonts/truetype/arimo/*.ttf"