// fb_plasma.c
// V3S framebuffer 无限动态分形 (Plasma)
// gcc -O2 -o fb_plasma fb_plasma.c -lm
#define _DEFAULT_SOURCE
// fb_plasma_fast.c
// V3S framebuffer 等离子分形动画（整数版）

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/fb.h>
#include <math.h>
#define TABLE 512
static int16_t sintable[TABLE];

// 生成 sin wave（整数）
void init_sintable() {
    for (int i = 0; i < TABLE; i++)
        sintable[i] = (int)(32767 * sin(i * 6.28318f / TABLE));
}

int main() {
    init_sintable();

    int fb = open("/dev/fb0", O_RDWR);
    if (fb < 0) { perror("open fb0"); return 1; }

    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;

    ioctl(fb, FBIOGET_FSCREENINFO, &finfo);
    ioctl(fb, FBIOGET_VSCREENINFO, &vinfo);

    int W = vinfo.xres;
    int H = vinfo.yres;
    int stride = finfo.line_length / 4;

    size_t screensize = finfo.line_length * H;

    uint32_t *fbp = mmap(0, screensize,
            PROT_READ | PROT_WRITE, MAP_SHARED, fb, 0);

    if (fbp == MAP_FAILED) { perror("mmap"); return 1; }

    int t = 0;

    while (1)
    {
        t++;

        for (int y = 0; y < H; y++)
        {
            for (int x = 0; x < W; x++)
            {
                int v = 0;

                v += sintable[(x * 4 + (t * 3)) & (TABLE - 1)];
                v += sintable[(y * 4 + (t * 2)) & (TABLE - 1)];
                v += sintable[((x + y) * 3 + t * 4) & (TABLE - 1)];

                // 合成三路波形后范围约 -90000 ~ +90000
                v = (v >> 8) & 0xFF;  // 转成 0~255

                int r = v;
                int g = (v * 3) & 0xFF;
                int b = (255 - v);

                fbp[y * stride + x] = (r << 16) | (g << 8) | b;
            }
        }

        usleep(10);  
    }

    return 0;
}

