require recipes-core/images/core-image-base.bb

SUMMARY = "Finite CORE Linux image"

IMAGE_INSTALL:append = "\
    kernel-module-g-serial \
    memory-lcd-drm \
    bash \
    sudo \
    blink \
    gfxtest \
    compositor \
    font-arimo \
    font-dejavu \
    packagegroup-core-buildessential \
    libdrm-tests \
"

IMAGE_BOOT_FILES:append = "\
    overlays/sharp-drm-rpi.dtbo;overlays/sharp-drm-rpi.dtbo \
"

EXTRA_IMAGE_FEATURES += "tools-sdk dev-pkgs"