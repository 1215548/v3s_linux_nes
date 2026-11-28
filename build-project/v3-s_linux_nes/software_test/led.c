
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <unistd.h>  // usleep
#include <stdlib.h>  // exit

/* LED sysfs 路径数组，根据设备树 label 定义 */
const char* leds[] = {
    "/sys/class/leds/licheepi:blue:usr/brightness",
    "/sys/class/leds/licheepi:green:usr/brightness",
    "/sys/class/leds/licheepi:red:usr/brightness"
};

/* 写 LED 值，1 点亮，0 熄灭 */
void set_led(const char* path, int value) {
    FILE *f = fopen(path, "w");
    if (!f) {
        perror(path);
        return;
    }
    fprintf(f, "%d", value);
    fclose(f);
}

int main(void) {
    int num_leds = sizeof(leds) / sizeof(leds[0]);
    int i;  /* 循环变量提前声明，兼容 C90 */

    while (1) {
        for (i = 0; i < num_leds; i++) {
            set_led(leds[i], 1);      /* 点亮当前 LED */
            usleep(500000);           /* 0.5 秒延时 */
            set_led(leds[i], 0);      /* 熄灭当前 LED */
        }
    }

    return 0;
}
