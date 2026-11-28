#ifndef _DRV_DISPLAY_H
#define _DRV_DISPLAY_H
#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#define MAX_FILES           300
#define MAX_FILENAME_LEN       256
#define PAGE_ITEM           10

extern  char g_file_list[][MAX_FILENAME_LEN];

typedef struct 
{
    uint8_t       reflash_fla;      
    uint32_t    total_files;
    uint32_t    cur_files;//select_
    char            file_path[512];
}_menu_list_st;
extern _menu_list_st  menu_list_st;
typedef struct 
{
    int fla;
    int sel_fla;
    int index;
    int oldindex;
    int pressfla;
}_menu_st;
extern _menu_st menu_st;

typedef struct 
{
    int cnt;
    int fla;
}_key_st;
extern _key_st key_st[];
#define KEY_UP 0
#define KEY_DW 1
#define KEY_ENTER 2
#define KEY_MENU 3

void drv_clear_display(void);
int drv_display_test(void);
void drv_get_vinfo(void);
void drv_scan_nes(const char *dir_path);
void drv_show_game_list(int *item);
int drv_printf(const char *format, ...);


#ifdef __cplusplus
}
#endif

#endif