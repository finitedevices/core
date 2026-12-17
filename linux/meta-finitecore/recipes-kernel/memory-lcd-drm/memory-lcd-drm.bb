SUMMARY = "Sharp Memory LCD DRM/KMS driver"
DESCRIPTION = "Linux DRM/KMS driver for Sharp, JDI and AUO memory LCD panels on Raspberry Pi, with 2/8/64-color rendering and DKMS support."
HOMEPAGE = "https://github.com/hishizuka/memory-lcd-drm"
LICENSE = "GPL-2.0-or-later"
LIC_FILES_CHKSUM = "file://LICENSE;md5=2b6d84baa4475b629a996c9ed1e4a4d0"

SRC_URI = "git://github.com/hishizuka/memory-lcd-drm.git;protocol=https;branch=master"
SRCREV = "3b23cb9861ec6271898f3012a1a3a407c508ac4a"

S = "${WORKDIR}/git"
B = "${WORKDIR}/build"

inherit module

DEPENDS += "dtc-native"

KERNEL_MODULE_AUTOLOAD = "sharp-drm"

do_configure[noexec] = "1"

do_compile() {
    install -d ${B}

    oe_runmake -C ${STAGING_KERNEL_DIR} \
        M=${S} \
        modules

    dtc -@ \
        -I dts \
        -O dtb \
        -W no-unit_address_vs_reg \
        -o "${B}/build/overlays/sharp-drm-rpi.dts"
}

do_install() {
    install -d "${D}${noarch_base_libdir}/modules/${KERNEL_VERSION}/extra"

    install -m 644 \
        "${S}/sharp-drm.ko" \
        "${D}${noarch_base_libdir}/modules/${KERNEL_VERSION}/extra/"

    install -d ${D}/boot/overlays

    install -m 644 \
        "${B}/sharp-drm.dtbo" \
        "${D}/boot/overlays/sharp-drm.dtbo"
}

FILES:${PN} += "/boot/overlays/sharp-drm.dtbo"