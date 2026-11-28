#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <linux/fb.h>
#include <unistd.h>
#include <string.h>
#include <stdint.h>
#include <dirent.h>   // ← 新增：用于目录操作
#include "lcdfont.h"

// XRGB8888 格式（无 Alpha，保留位为 0）
uint32_t xrgb8888(uint8_t r, uint8_t g, uint8_t b) {
    return (0x00 << 24) | (r << 16) | (g << 8) | b;
}

// 在 fb 上绘制放大后的字符
void draw_char(uint32_t *fb_mem, int width, int height, int x0, int y0, char ch, uint32_t color, int scale) {
    if (ch < ' ' || ch > 127) return; // 超出 lcdfont.h 范围则跳过
    const unsigned char *font = ascii_1608[ch - ' ']; // lcdfont.h 中 [0] 对应 ' '
    int font_width = 8;
    int font_height = 16;

    for (int dy = 0; dy < font_height; dy++) {
        unsigned char row = font[dy];
        for (int dx = 0; dx < font_width; dx++) {
            if (row & (1 << dx)) { // 注意：你已确认字模是 bit0=最左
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

// 绘制字符串
void draw_string(uint32_t *fb_mem, int width, int height, int x, int y, const char *str, uint32_t color, int scale) {
    int char_spacing = 8 * scale; // 字符间距（无额外空隙）
    int i = 0;
    while (str[i] && x < width) {
        draw_char(fb_mem, width, height, x, y, str[i], color, scale);
        x += char_spacing;
        i++;
    }
}





int drv_display_test() {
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
        fprintf(stderr, "Only 32bpp (XRGB8888) supported. BPP: %d\n", vinfo.bits_per_pixel);
        close(fb_fd);
        return 1;
    }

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

    // 设置字体参数
    int scale = 2; // 放大倍数（建议 2，否则一行显示不了几个字符）
    uint32_t color = xrgb8888(255, 255, 255); // 白色

    // 要列出的目录（可修改）
    const char *dir_path = "/usr/create_by_E/rom";
    DIR *dir = opendir(dir_path);
    if (!dir) {
        perror("opendir");
        // 画错误信息
        draw_string(fb_mem, width, height, 10, 10, "Failed to open dir!", color, scale);
        sleep(3);
        goto cleanup;
    }

    // 开始绘制
    int x_start = 10;
    int y_start = 10;
    int line_height = 16 * scale + 4; // 行高（加一点间距）

    struct dirent *entry;
    int line = 0;

    draw_string(fb_mem, width, height, x_start, y_start + line * line_height, "Files in /mnt:", color, scale);
    line++;

    while ((entry = readdir(dir)) != NULL) {
        // 跳过 "." 和 ".."
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        int y_pos = y_start + line * line_height;
        if (y_pos >= height) break; // 防止超出屏幕

        draw_string(fb_mem, width, height, x_start, y_pos, entry->d_name, color, scale);
        line++;
    }

    closedir(dir);

    printf("目录内容已显示在屏幕，5秒后退出...\n");
    sleep(5);
    printf("5秒后退出...\n");
    memset(fb_mem, 0, screensize);
    close(fb_fd);
cleanup:
    munmap(fb_mem, screensize);
    close(fb_fd);
    return 0;
}
/////////////////////////////
#include "drv_display.h"
 char g_file_list[MAX_FILES][MAX_FILENAME_LEN];
static int g_file_count = -1;
struct fb_var_screeninfo vinfo;
int width ;
int height;
int scale = 2; 
uint32_t x_base=50;
uint32_t y_base=10;
int line_height = 16 * 2 + 4; //scale
size_t screensize ;
uint32_t *fb_mem =NULL;
uint32_t PenClor ; 
#define NORMAL_COLOR xrgb8888(255, 255, 255) 
#define HIGHLIGHT_COLOR xrgb8888(255, 0, 0)
#define BANNER_COLOR xrgb8888(54, 126, 127)
_menu_list_st  menu_list_st;
_menu_st menu_st;
_key_st key_st[4];
int drv_printf(const char *format, ...) {
    va_list args;
    int ret;

    va_start(args, format);
    ret = vprintf(format, args);  // 调用底层 vprintf
    va_end(args);

    fflush(stdout);               // 强制立即输出

    return ret;                   // 返回打印的字符数（和 printf 一致）
}
void drv_get_vinfo(void)
{
        int fb_fd = open("/dev/fb0", O_RDWR);
    if (fb_fd == -1) {
        perror("open /dev/fb0");
        return 1;
    }
    if (ioctl(fb_fd, FBIOGET_VSCREENINFO, &vinfo)) {
        perror("ioctl");
        close(fb_fd);
        return 1;
    }
    if (vinfo.bits_per_pixel != 32) {
        fprintf(stderr, "Only 32bpp (XRGB8888) supported. BPP: %d\n", vinfo.bits_per_pixel);
        close(fb_fd);
        return 1;
    }

    if (vinfo.red.offset != 16 || vinfo.green.offset != 8 || vinfo.blue.offset != 0 || vinfo.transp.length != 0) {
        fprintf(stderr, "Unexpected pixel format: R=%d G=%d B=%d A_len=%d\n",
                vinfo.red.offset, vinfo.green.offset, vinfo.blue.offset, vinfo.transp.length);
        close(fb_fd);
        return 1;
    }

     width = vinfo.xres;
     height = vinfo.yres;
     screensize = width * height * 4;
    PenClor= xrgb8888(255, 255, 255);
    fb_mem = mmap(NULL, screensize, PROT_READ | PROT_WRITE, MAP_SHARED, fb_fd, 0);
    if (fb_mem == MAP_FAILED) {
        perror("mmap");
        close(fb_fd);
        return 1;
    }
     memset(fb_mem, 0, screensize);
}
void drv_clear_display(void)
{
    memset(fb_mem, 0, screensize);
}
void drv_scan_nes(const char *dir_path)
{
    if (g_file_count != -1) return; // 已扫描过

    DIR *dir = opendir(dir_path);
    if (!dir) {
        perror("opendir in select_game");
        g_file_count = 0;
        return;
    }

    struct dirent *entry;
    g_file_count = 0;
     while ((entry = readdir(dir)) != NULL&& g_file_count < MAX_FILES) 
     {
        // 跳过 "." 和 ".."
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;
        const char *ext = strrchr(entry->d_name, '.');
        if ((ext && strcasecmp(ext, ".nes") == 0) ||(ext && strcasecmp(ext, ".NES") == 0))
        {
            strncpy(g_file_list[g_file_count], entry->d_name, MAX_FILENAME_LEN - 1);
            g_file_list[g_file_count][MAX_FILENAME_LEN - 1] = '\0';
            g_file_count++;
        }
    }
    closedir(dir);
    menu_list_st.total_files=g_file_count;
}

void  drv_draw_string(int   x_start,int     y_row,char * str,uint32_t color,int scale)
{
    draw_string(fb_mem, width, height, x_base+x_start, y_base + y_row * line_height, str, color, scale);
}
void drv_show_game_list(int *item)
{
    char tip_string[100];
    PenClor=BANNER_COLOR;
    drv_draw_string(10,0,"scan nes rom files...",PenClor,scale);
    drv_draw_string(10,11,"Simple FC Game @byE 25/12/09",PenClor,scale);
    sprintf(tip_string,"Found Files:%d  ",g_file_count);
    drv_draw_string(20+strlen("scan nes rom files...")*16,0,tip_string,PenClor,scale);
    printf("g_file_count:%d\r\n",g_file_count);
   if((g_file_count==0)||(g_file_count==-1))//no file or error
    {
            drv_draw_string(x_base,1,"no  nes files found!",PenClor,scale);
            printf("no nes files found!\r\n");
    }
    else
    {
        // for(int boo=0;boo<PAGE_ITEM;boo++)
        // {
        //         PenClor=(boo==item)?HIGHLIGHT_COLOR:NORMAL_COLOR;
        //          drv_draw_string(x_base,boo+1,g_file_list[boo],PenClor,scale);            
        //          printf("%s\r\n",g_file_list[boo]);
        // }
    int total = menu_list_st.total_files;

    // ---- 首尾循环 ----
    *item = (*item + total) % total;

    // ---- 计算 start，使 item 尽量居中 ----
    int start = *item - (PAGE_ITEM / 2);

    // 限制 start 范围
    int max_start = total - PAGE_ITEM;
    if (max_start < 0) max_start = 0;

    if (start < 0) start = 0;
    if (start > max_start) start = max_start;

    char str_index[10];

    // ---- 显示 PAGE_ITEM 项 ----
    for (int i = 0; i < PAGE_ITEM; i++)
        {
            int index = start + i;
            if (index >= total) break;

            menu_list_st.cur_files = index;

            PenClor = (index == *item) ? HIGHLIGHT_COLOR : NORMAL_COLOR;

            sprintf(str_index,"%03d",index+1);
            drv_draw_string(10,i + 1,str_index,PenClor,scale);
            drv_draw_string(x_base+20,i + 1, g_file_list[index],PenClor,scale);
            printf("%s\r\n", g_file_list[index]);
        }
    }
}