SUMMARY = "Sharp Memory LCD DRM/KMS driver"
DESCRIPTION = "Linux DRM/KMS driver for Sharp, JDI and AUO memory LCD panels on Raspberry Pi, with 2/8/64-color rendering and DKMS support."
HOMEPAGE = "https://github.com/hishizuka/memory-lcd-drm"
LICENSE = "GPL-2.0-or-later"
LIC_FILES_CHKSUM = "file://LICENSE;md5=2b6d84baa4475b629a996c9ed1e4a4d0"

SRC_URI = "git://github.com/hishizuka/memory-lcd-drm.git;protocol=https;branch=master"
SRCREV = "3b23cb9861ec6271898f3012a1a3a407c508ac4a"

B = "${WORKDIR}/build"

inherit module deploy

DEPENDS += "dtc-native"

KERNEL_MODULE_AUTOLOAD = "sharp-drm"

do_configure[noexec] = "1"

do_compile() {
    install -d ${B}

    # Build kernel module
    oe_runmake -C ${STAGING_KERNEL_DIR} \
        M=${S} \
        modules

    # Build device tree overlay
    dtc -@ \
        -I dts \
        -O dtb \
        -W no-unit_address_vs_reg \
        -o "${B}/sharp-drm-rpi.dtbo" \
        "${S}/overlays/sharp-drm-rpi.dts"

    # Build framebuffer initialisation helper
    ${CC} ${CPPFLAGS} ${CFLAGS} ${LDFLAGS} \
        -o "${B}/mip-redraw" \
        "${S}/scripts/mip_redraw.c"
}

do_install() {
    install -d "${D}${nonarch_base_libdir}/modules/${KERNEL_VERSION}/extra"
    install -m 644 "${S}/sharp-drm.ko" "${D}${nonarch_base_libdir}/modules/${KERNEL_VERSION}/extra/"

    install -d "${D}${libexecdir}/sharp-drm"
    install -m 755 "${B}/mip-redraw" "${D}${libexecdir}/sharp-drm/mip-redraw"
}

do_deploy() {
    install -d "${DEPLOYDIR}/overlays"

    install -m 644 \
        "${B}/sharp-drm-rpi.dtbo" \
        "${DEPLOYDIR}/overlays/sharp-drm-rpi.dtbo"
}

FILES:${PN} += "\
    ${nonarch_base_libdir}/modules/${KERNEL_VERSION}/extra/sharp-drm.ko \
    ${libexecdir}/sharp-drm/mip-redraw \
"

addtask deploy after do_compile before do_build