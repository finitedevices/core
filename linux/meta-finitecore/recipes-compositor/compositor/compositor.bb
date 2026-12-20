SUMMARY = "Finite CORE compositor and shell"
DESCRIPTION = "Main graphical compositor and user interface shell for Finite CORE."
LICENSE = "MIT"

inherit externalsrc cmake

EXTERNALSRC = "${COREBASE}/../../compositor"
EXTERNALSRC_BUILD = "${WORKDIR}/build"

DEPENDS += "freetype icu harfbuzz"

EXTRA_OECMAKE += " \
    -DCORE_EVENT_NATIVE=1 \
    -DCORE_DISP_FB=/dev/fb1 \
"