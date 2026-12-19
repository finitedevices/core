#ifdef CORE_DISP_FB

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/fb.h>

#include "display.h"

Status init_displays() {
    int fd = open(CORE_DISP_FB, O_RDWR);

    if (fd < 0) {
        return status = ERR_DISP_INIT;
    }

    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;

    if (ioctl(fd, FBIOGET_VSCREENINFO, &vinfo) < 0) {
        close(fd);

        return status = ERR_DISP_INIT;
    }

    if (ioctl(fd, FBIOGET_FSCREENINFO, &finfo) < 0) {
        close(fd);

        return status = ERR_DISP_INIT;
    }

    unsigned int width = vinfo.xres;
    unsigned int height = vinfo.yres;

    size_t internal_fb_size = finfo.smem_len;

    uint32_t* internal_fb = mmap(NULL, finfo.smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    if (internal_fb == MAP_FAILED) {
        close(fd);

        return status = ERR_DISP_INIT;
    }

    uint32_t* fb = calloc((size_t)width * (size_t)height, sizeof(uint32_t));

    if (!fb) {
        munmap(fb, internal_fb_size);
        close(fd);

        return status = ERR_MEMORY;
    }

    displays = malloc(sizeof(Display));

    if (!displays) {
        close(fd);

        return status = ERR_MEMORY;
    }

    displays[0] = (Display) {
        .is_primary = true,
        .colours = DISPLAY_COLOURS_MONO,
        .fb = fb,
        .internal_fb = internal_fb,
        .width = width,
        .height = height,
        .fd = fd,
        .internal_fb_size = internal_fb_size
    };

    display_count = 1;

    return OK;
}

void update_displays() {
    for (size_t i = 0; i < display_count; i++) {
        Display* display = &displays[i];

        memcpy(display->internal_fb, display->fb, display->internal_fb_size);
    }
}

void close_displays() {
    for (size_t i = 0; i < display_count; i++) {
        Display* display = &displays[i];

        free(display->fb);

        munmap(display->internal_fb, display->internal_fb_size);
        close(display->fd);
    }

    free(displays);

    displays = NULL;
    display_count = 0;
}

#endif