#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <linux/fb.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include  "lcdfont.h"
// 修正后的字体（8x16）
static const unsigned char font8x16[128][16] = {
    [0] = {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    [65] = {0x00,0x00,0x00,0x08,0x08,0x18,0x14,0x14,0x24,0x3C,0x22,0x42,0x42,0xE7,0x00,0x00},
    [66] = {0x00,0x00,0xFC,0x66,0x66,0x66,0x7C,0x66,0x66,0x66,0x66,0x66,0xFC,0x00,0x00,0x00},
    [67] = {0x00,0x00,0x3C,0x66,0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x66,0x3C,0x00,0x00,0x00},
};

// XRGB8888 格式（无 Alpha，保留位为 0）
uint32_t xrgb8888(uint8_t r, uint8_t g, uint8_t b) {
    return (0x00 << 24) | (r << 16) | (g << 8) | b;
}

// 在 fb 上绘制放大后的字符
void draw_char(uint32_t *fb_mem, int width, int height, int x0, int y0, char ch, uint32_t color, int scale) {
    const unsigned char *font =ascii_1608 [ch-' '];//font8x16 usre lcdfont.h
    int font_width = 8;
    int font_height = 16;

    for (int dy = 0; dy < font_height; dy++) {
        unsigned char row = font[dy];
        for (int dx = 0; dx < font_width; dx++) {
            if (row & (1 << (dx))) {//row & (1 << (7 - dx)
                // 绘制一个放大的像素块
                for (int sy = 0; sy < scale; sy++) {
                    for (int sx = 0; sx < scale; sx++) {
                        int x = x0 + dx * scale + sx;
                        int y = y0 + dy * scale + sy;
                        if (x >= 0 && x < width && y >= 0 && y < height) {
                            fb_mem[y * width + x] = color;
                        }
                    }
                }
            }
        }
    }
}

int main() {
    int fb_fd = open("/dev/fb0", O_RDWR);
    if (fb_fd == -1) {
        perror("open /dev/fb0");
        return 1;
    }

    struct fb_var_screeninfo vinfo;
    if (ioctl(fb_fd, FBIOGET_VSCREENINFO, &vinfo)) {
        perror("ioctl");
        close(fb_fd);
        return 1;
    }

    if (vinfo.bits_per_pixel != 32) {
        fprintf(stderr, "Only 32bpp (XRGB8888) supported in this example. BPP: %d\n", vinfo.bits_per_pixel);
        close(fb_fd);
        return 1;
    }

    // 确认格式为 XRGB8888
    if (vinfo.red.offset != 16 || vinfo.green.offset != 8 || vinfo.blue.offset != 0 || vinfo.transp.length != 0) {
        fprintf(stderr, "Unexpected pixel format: R=%d G=%d B=%d A_len=%d\n",
                vinfo.red.offset, vinfo.green.offset, vinfo.blue.offset, vinfo.transp.length);
        close(fb_fd);
        return 1;
    }

    int width = vinfo.xres;
    int height = vinfo.yres;
    size_t screensize = width * height * 4;

    uint32_t *fb_mem = mmap(NULL, screensize, PROT_READ | PROT_WRITE, MAP_SHARED, fb_fd, 0);
    if (fb_mem == MAP_FAILED) {
        perror("mmap");
        close(fb_fd);
        return 1;
    }

    // 清屏为黑色
    memset(fb_mem, 0, screensize);

    // 显示 "ABC"，放大倍数为 4，起始位置 (50, 50)
    int scale = 4;
    int x_start = 50;
    int y_start = 50;
    int aa=0;
    int char_spacing = 8 * scale + 10; // 每个字符宽8像素，加上间距
    uint32_t color = xrgb8888(255, 255, 255); // 白色 (XRGB)

    draw_char(fb_mem, width, height, x_start, y_start, 'A', color, scale);
    draw_char(fb_mem, width, height, x_start + char_spacing, y_start, 'B', color, scale);
    draw_char(fb_mem, width, height, x_start + char_spacing * 2, y_start, 'C', color, scale);

    printf("显示 ABC 字符（XRGB8888），放大倍数 %d，持续 5 秒...\n", scale);
    sleep(5);
    // while(1)
    // {
    //     if(aa)
    //     {
    //             draw_char(fb_mem, width, height, x_start, y_start, 'A', color, scale);
    //             printf("A");
    //             fflush(stdout);
    //     }
    //     else
    //     {
    //             draw_char(fb_mem, width, height, x_start, y_start, 'A', xrgb8888(0X0F, 0XF0, 0XFF), scale);
    //             printf("0");
    //             fflush(stdout);
    //     }
           
    //        sleep(1);
    //        aa++;
    //        aa%=2;
    // }
    munmap(fb_mem, screensize);
    close(fb_fd);
    return 0;
}