SUMMARY = "DejaVu font"
LICENSE = "Bitstream-Vera"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/Bitstream-Vera;md5=8c4328074cf50f27d3efb9aae5a87f4a"

inherit fontcache

S = "${UNPACKDIR}"

SRC_URI = " \
    file://DejaVuMathTeXGyre.ttf \
    file://DejaVuSans-BoldOblique.ttf \
    file://DejaVuSans-Bold.ttf \
    file://DejaVuSansCondensed-BoldOblique.ttf \
    file://DejaVuSansCondensed-Bold.ttf \
    file://DejaVuSansCondensed-Oblique.ttf \
    file://DejaVuSansCondensed.ttf \
    file://DejaVuSans-ExtraLight.ttf \
    file://DejaVuSansMono-BoldOblique.ttf \
    file://DejaVuSansMono-Bold.ttf \
    file://DejaVuSansMono-Oblique.ttf \
    file://DejaVuSansMono.ttf \
    file://DejaVuSans-Oblique.ttf \
    file://DejaVuSans.ttf \
    file://DejaVuSerif-BoldItalic.ttf \
    file://DejaVuSerif-Bold.ttf \
    file://DejaVuSerifCondensed-BoldItalic.ttf \
    file://DejaVuSerifCondensed-Bold.ttf \
    file://DejaVuSerifCondensed-Italic.ttf \
    file://DejaVuSerifCondensed.ttf \
    file://DejaVuSerif-Italic.ttf \
    file://DejaVuSerif.ttf \
"

do_install() {
    install -d ${D}${datadir}/fonts/truetype/dejavu
    install -m 644 ${S}/*.ttf ${D}${datadir}/fonts/truetype/dejavu/
}

FILES:${PN} = "${datadir}/fonts/truetype/dejavu/*.ttf"