#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#define WIDTH 400
#define HEIGHT 240
#define BPP 4

#define BLACK 0x00000000
#define WHITE 0x00FFFFFF

char logo_pixels[] = {
    1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1,
    1, 0, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1,
    1, 0, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 1, 1, 1,
    1, 0, 0, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0,
    1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 0, 0, 0, 0, 1, 1, 1, 1
};

int logo_width = 19;
int logo_height = 5;
int logo_pixel_density = 16;

void clear(uint32_t* fb, uint32_t colour) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            fb[y * WIDTH + x] = colour;
        }
    }
}

void draw_rect(uint32_t* fb, int x, int y, int width, int height, uint32_t colour) {
    for (int yi = y; yi < y + height; yi++) {
        for (int xi = x; xi < x + width; xi++) {
            if (xi >= WIDTH || yi >= HEIGHT) {
                continue;
            }

            fb[(yi * WIDTH) + xi] = colour;
        }
    }
}

int main(int argc, char* argv[]) {
    int fd = open("/dev/fb1", O_RDWR);

    if (fd < 0) {
        return 1;
    }

    size_t size = WIDTH * HEIGHT * BPP;

    uint32_t* fb = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

    if (fb == MAP_FAILED) {
        close(fd);

        return 1;
    }

    clear(fb, WHITE);

    for (int ly = 0; ly < logo_height; ly++) {
        for (int lx = 0; lx < logo_width; lx++) {
            uint32_t colour = logo_pixels[(ly * logo_width) + lx] ? BLACK : WHITE;
            int x = ((WIDTH - (logo_width * logo_pixel_density)) / 2) + (lx * logo_pixel_density);
            int y = ((HEIGHT - (logo_height * logo_pixel_density)) / 2) + (ly * logo_pixel_density);

            draw_rect(fb, x, y, logo_pixel_density, logo_pixel_density, colour);
        }
    }

    sleep(1);

    munmap(fb, size);
    close(fd);

    return 0;
}