#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <linux/input.h>
#define DEV1_USE 1
// 设备路径（请根据实际 evtest 结果确认）
// #define LRADC_EVENT_DEV   "/dev/input/event0"
// no use LRADC_KEY
#define GPIO_KEYS_POLL_PATH "/dev/input/event0"
// #define  GPIO_KEYS_PATH  "/dev/input/event3"
#if DEV1_USE
#define GPIO_KEYS_DEV "/dev/input/event3"
#endif
#define FUN_KEY_PATH    "/dev/input/event1"
// 全局手柄状态（bit0=A, bit1=B, bit2=Select, bit3=Start, bit4=Up, bit5=Down, bit6=Left, bit7=Right）
static unsigned char g_joypad_state = 0;
static pthread_mutex_t g_tMutex = PTHREAD_MUTEX_INITIALIZER;

// 处理 input event 并更新 g_joypad_state
static void process_input_event(struct input_event *ev)
{
    if (ev->type != EV_KEY)
        return;
    if (ev->value > 1)
        return; // 只处理 press(1)/release(0)

    unsigned char mask = 0;
    switch (ev->code)
    {
    // case KEY_VOLUMEUP:        mask = (1 << 4); break;
    // case KEY_VOLUMEDOWN:      mask = (1 << 5); break;
    // case KEY_LEFT:      mask = (1 << 6); break;
    // case KEY_RIGHT:     mask = (1 << 7); break;
    // case KEY_SELECT:    mask = (1 << 2); break; // Select → bit2
    // case KEY_OK:        mask = (1 << 3); break; // Start  → bit3
    // case BTN_A:
    // case KEY_Z:         mask = (1 << 0); break; // A
    // case BTN_B:
    // case KEY_X:         mask = (1 << 1); break; // B
    case KEY_T:
        mask = (1 << 4);
        break;
    case KEY_P:
        mask = (1 << 5);
        break;
    case KEY_V:
        mask = (1 << 6);
        break;
    case KEY_Q:
        mask = (1 << 7);
        break;
    case KEY_S:
        mask = (1 << 2);
        break; // Select → bit2
    case KEY_O:
        mask = (1 << 3);
        break; // Start  → bit3
    case KEY_R:
    case KEY_U:
        mask = (1 << 0);
        break; // A
    case KEY_N:
    case KEY_X:
        mask = (1 << 1);
        break; // B

    default:
        return;
    }

    pthread_mutex_lock(&g_tMutex);
    if (ev->value)
    {
        g_joypad_state |= mask;
    }
    else
    {
        g_joypad_state &= ~mask;
    }
    pthread_mutex_unlock(&g_tMutex);
}

#define     _KEY_VOLUMEUP                     0X01
#define     _KEY_VOLUMEDOWN              0X02
#define     _KEY_SELECT                             0X04
#define     _KEY_OK                                       0X08
unsigned char g_funkey_sta;
static void process_x_input_event(struct input_event *ev)
{
    static unsigned char last_mask=0;
    unsigned char mask = 0;
     if (ev->type != EV_KEY)
        return;
    if (ev->value > 1)
        return; // 只处理 press(1)/release(0)

    if (ev->type != EV_KEY)
        return;
    if (ev->value > 1)
        return; // 只处理 press(1)/release(0)

   
    if(ev->code==KEY_VOLUMEUP)
    {
            if(ev->value!=0)
            {
                mask|=_KEY_VOLUMEUP;
            }
            else
            {
                mask&=~_KEY_VOLUMEUP;
            }
    }
    if(ev->code==KEY_VOLUMEDOWN)
    {
            if(ev->value!=0)
            {
                mask|=_KEY_VOLUMEDOWN;
            }
            else
            {
                mask&=~_KEY_VOLUMEDOWN;
            }
    }
    if(ev->code==KEY_SELECT)
    {
            if(ev->value!=0)
            {
                mask|=_KEY_SELECT;
            }
            else
            {
                mask&=~_KEY_SELECT;
            }
    }
    if(ev->code==KEY_OK)
    {
            if(ev->value!=0)
            {
                mask|=_KEY_OK;
            }
            else
            {
                mask&=~_KEY_OK;
            }
    }
    if(last_mask!=mask)
    {
        last_mask=mask;
         printf("[fun_key] :     %02x\n",mask);
         g_funkey_sta=last_mask;
    }
}
static void *input_x_thread_func(void *arg)
{
    const char *dev_path = (const char *)arg;
    int fd = open(dev_path, O_RDONLY | O_NONBLOCK);
    if (fd < 0)
    {
        perror(dev_path);
        return NULL;
    }

    struct input_event ev;
    while (1)
    {
        ssize_t rd = read(fd, &ev, sizeof(ev));
        if (rd == sizeof(ev))
        {
            process_x_input_event(&ev);
        }
        else
        {
            usleep(1000); // 1ms 轮询
        }
    }
    close(fd);
    return NULL;
}




// 通用读取线程
static void *input_thread_func(void *arg)
{
    const char *dev_path = (const char *)arg;
    int fd = open(dev_path, O_RDONLY | O_NONBLOCK);
    if (fd < 0)
    {
        perror(dev_path);
        return NULL;
    }

    struct input_event ev;
    while (1)
    {
        ssize_t rd = read(fd, &ev, sizeof(ev));
        if (rd == sizeof(ev))
        {
            process_input_event(&ev);
        }
        else
        {
            usleep(100); // 0.1ms 轮询
        }
    }
    close(fd);
    return NULL;
}

// 初始化：启动两个监听线程
int InitJoypadInput(void)
{
    printf("Joypad input init...\n");
    pthread_t t_gpio_Keys_poll;
    pthread_create(&t_gpio_Keys_poll, NULL, input_thread_func, (void *)GPIO_KEYS_POLL_PATH);
    pthread_detach(t_gpio_Keys_poll);

#if DEV1_USE
    pthread_t t_gpio_Keys;
    pthread_create(&t_gpio_Keys, NULL, input_thread_func, (void *)GPIO_KEYS_DEV);
    pthread_detach(t_gpio_Keys);
#endif

    printf("Joypad threads started.\n");

    pthread_t t_gpio_lradc;
    pthread_create(&t_gpio_lradc, NULL, input_x_thread_func, (void *)FUN_KEY_PATH);
    pthread_detach(t_gpio_lradc);
    return 0;
}

// InfoNES 调用此函数获取当前手柄状态（非阻塞 + 调试输出）
int GetJoypadInput(void)
{
    static int last_state = -1; // 用于检测变化

    pthread_mutex_lock(&g_tMutex);
    int state = g_joypad_state;
    pthread_mutex_unlock(&g_tMutex);

    // 仅当状态变化时打印（避免刷屏）
    if (state != last_state)
    {
        printf("[Joypad] State changed: 0x%02X (binary: %08b)\n", state, state);
        last_state = state;
    }

    return state;
}
int GetFunKeyInput(void)
{
    return(g_funkey_sta);
}
// （可选）退出函数
void ExitJoypadInput(void)
{
    // 实际项目中可设置退出标志并 join 线程
    printf("Enter  -->ExitJoypadInput\n");
}