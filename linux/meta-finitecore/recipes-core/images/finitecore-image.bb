require recipes-core/images/core-image-base.bb

SUMMARY = "Finite CORE Linux image"

IMAGE_INSTALL:append = "\
    kernel-module-g-serial \
    memory-lcd-drm \
    bash \
    sudo \
    blink \
    packagegroup-core-buildessential \
"

EXTRA_IMAGE_FEATURES += "tools-sdk dev-pkgs"