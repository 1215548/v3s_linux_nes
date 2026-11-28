// fb_gradient_loop.c
// 32bpp framebuffer 渐变测试 (自动 1 秒切换颜色)
//
// 编译:
// arm-linux-gnueabihf-gcc -O2 -o fb_gradient_loop fb_gradient_loop.c
//
// 运行:
// ./fb_gradient_loop

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <stdint.h>
#include <time.h>
#include <math.h>

static inline uint32_t pack_rgb32(uint8_t r, uint8_t g, uint8_t b) {
    return (r << 16) | (g << 8) | b;
}

int main() {
    const char *fbpath = "/dev/fb0";
    int fb = open(fbpath, O_RDWR);
    if (fb < 0) {
        perror("open fb0");
        return 1;
    }

    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;
    ioctl(fb, FBIOGET_FSCREENINFO, &finfo);
    ioctl(fb, FBIOGET_VSCREENINFO, &vinfo);

    if (vinfo.bits_per_pixel != 32) {
        printf("Only works for 32bpp framebuffer\n");
        return 1;
    }

    size_t screensize = finfo.smem_len;
    uint32_t *fbp = mmap(NULL, screensize, PROT_READ | PROT_WRITE, MAP_SHARED, fb, 0);
    if (fbp == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    int W = vinfo.xres;
    int H = vinfo.yres;
    int stride = finfo.line_length / 4;

    printf("Gradient loop started.\n");

    int mode = 0;
    const int total_modes = 3;

    while (1) {
        mode = (mode + 1) % total_modes;
        printf("Switching color mode = %d\n", mode);

        // 基色选择
        uint8_t base_r = (mode == 0) ? 255 : 0;
        uint8_t base_g = (mode == 1) ? 255 : 0;
        uint8_t base_b = (mode == 2) ? 255 : 0;

        // 中心点 (屏幕中心)
        int cx = W / 2;
        int cy = H / 2;

        // 最大半径
        float maxdist = sqrtf(cx * cx + cy * cy);

        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x++) {

                float dx = x - cx;
                float dy = y - cy;
                float dist = sqrtf(dx * dx + dy * dy);
                float fade = 1.0f - dist / maxdist;
                if (fade < 0) fade = 0;

                uint8_t r = (uint8_t)(base_r * fade);
                uint8_t g = (uint8_t)(base_g * fade);
                uint8_t b = (uint8_t)(base_b * fade);

                fbp[y * stride + x] = pack_rgb32(r, g, b);
            }
        }

        sleep(1);  // 1 秒后切换下一种颜色
    }

    munmap(fbp, screensize);
    close(fb);
    return 0;
}
