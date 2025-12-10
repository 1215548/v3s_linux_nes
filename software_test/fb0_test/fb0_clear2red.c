// fb_color_cycle.c
// 32bpp framebuffer 自动循环显示红、绿、蓝、白色，每秒切换
// 编译：arm-linux-gnueabihf-gcc -O2 -o fb_color_cycle fb_color_cycle.c
// 运行：sudo ./fb_color_cycle

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <stdint.h>
#include <errno.h>

int main() {
    const char *fbpath = "/dev/fb0";
    int fb = open(fbpath, O_RDWR);
    if (fb < 0) { 
        perror("open fb0"); 
        return 1; 
    }

    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;
    if (ioctl(fb, FBIOGET_FSCREENINFO, &finfo) < 0) { 
        perror("FBIOGET_FSCREENINFO"); 
        close(fb); 
        return 1; 
    }
    if (ioctl(fb, FBIOGET_VSCREENINFO, &vinfo) < 0) { 
        perror("FBIOGET_VSCREENINFO"); 
        close(fb); 
        return 1; 
    }

    printf("Framebuffer: %dx%d, %d bpp\n", vinfo.xres, vinfo.yres, vinfo.bits_per_pixel);
    printf("Red offset=%d, Green offset=%d, Blue offset=%d\n",
           vinfo.red.offset, vinfo.green.offset, vinfo.blue.offset);

    if (vinfo.bits_per_pixel != 32) {
        fprintf(stderr,"This test only works for 32bpp framebuffer\n");
        close(fb);
        return 1;
    }

    size_t screensize = finfo.smem_len ? finfo.smem_len :
                        vinfo.xres * vinfo.yres * vinfo.bits_per_pixel / 8;

    uint32_t *pixels = mmap(NULL, screensize, PROT_READ | PROT_WRITE, MAP_SHARED, fb, 0);
    if (pixels == MAP_FAILED) { 
        perror("mmap"); 
        close(fb); 
        return 1; 
    }

    int rowstride = finfo.line_length / 4;

    // 定义循环颜色数组 (R,G,B)
    uint32_t colors[] = {
        0x00FF0000, // 红色
        0x0000FF00, // 绿色
        0x000000FF, // 蓝色
        0x00FFFFFF  // 白色
    };
    int color_count = sizeof(colors)/sizeof(colors[0]);
    int idx = 0;

    while(1) {
        uint32_t color = colors[idx];

        for(int y = 0; y < vinfo.yres; y++){
            for(int x = 0; x < vinfo.xres; x++){
                pixels[y * rowstride + x] = color;
            }
        }

        idx = (idx + 1) % color_count;
        sleep(1); // 每秒切换一次颜色
    }

    munmap(pixels, screensize);
    close(fb);
    return 0;
}
