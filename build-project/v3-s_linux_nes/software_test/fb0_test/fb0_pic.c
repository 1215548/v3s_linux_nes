// fb_display_png.c
// 在 framebuffer (/dev/fb0) 显示 PNG 图片
// 32bpp X8R8G8B8 假设 framebuffer 为 32bpp
// 编译：arm-linux-gnueabihf-gcc -O2 -o fb_display_png fb_display_png.c
// 运行：sudo ./fb_display_png image.png

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <stdint.h>
#include <string.h>

// stb_image 用于加载 PNG/JPG/BMP 等图片
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

int main(int argc, char *argv[]) {
    if(argc < 2) {
        printf("Usage: %s image.png\n", argv[0]);
        return 1;
    }

    const char *fbpath = "/dev/fb0";
    int fb = open(fbpath, O_RDWR);
    if(fb < 0) { perror("open fb0"); return 1; }

    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;

    if(ioctl(fb, FBIOGET_FSCREENINFO, &finfo) < 0) { perror("FBIOGET_FSCREENINFO"); close(fb); return 1; }
    if(ioctl(fb, FBIOGET_VSCREENINFO, &vinfo) < 0) { perror("FBIOGET_VSCREENINFO"); close(fb); return 1; }

    if(vinfo.bits_per_pixel != 32) {
        fprintf(stderr,"Only 32bpp framebuffer supported\n");
        close(fb);
        return 1;
    }

    size_t screensize = finfo.smem_len ? finfo.smem_len :
                        vinfo.xres * vinfo.yres * vinfo.bits_per_pixel / 8;

    uint32_t *fbp = mmap(NULL, screensize, PROT_READ | PROT_WRITE, MAP_SHARED, fb, 0);
    if(fbp == MAP_FAILED) { perror("mmap"); close(fb); return 1; }

    int rowstride = finfo.line_length / 4;

    // 加载图片
    int img_w, img_h, channels;
    unsigned char *img_data = stbi_load(argv[1], &img_w, &img_h, &channels, 3);
    if(!img_data) { fprintf(stderr,"Failed to load image %s\n", argv[1]); munmap(fbp, screensize); close(fb); return 1; }

    // 显示图片
    int max_w = (img_w < vinfo.xres) ? img_w : vinfo.xres;
    int max_h = (img_h < vinfo.yres) ? img_h : vinfo.yres;

    for(int y=0; y<max_h; y++) {
        for(int x=0; x<max_w; x++) {
            unsigned char r = img_data[(y*img_w + x)*3 + 0];
            unsigned char g = img_data[(y*img_w + x)*3 + 1];
            unsigned char b = img_data[(y*img_w + x)*3 + 2];

            fbp[y*rowstride + x] = (r << vinfo.red.offset) |
                                    (g << vinfo.green.offset) |
                                    (b << vinfo.blue.offset);
        }
    }

    stbi_image_free(img_data);

    printf("Image displayed. Press Ctrl+C to exit.\n");
    while(1) sleep(1);

    munmap(fbp, screensize);
    close(fb);
    return 0;
}
