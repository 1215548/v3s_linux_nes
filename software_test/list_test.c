#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
int main(void)
{
    DIR *path=opendir("/home/ubt/桌面/rom1");
    if(!path)   return 0;
    struct  dirent *de;
  while ((de = readdir(path)) != NULL) {
        // 判断是否以 ".nes" 结尾
        if (strstr(de->d_name, ".nes") != NULL) {
            printf("%s\n", de->d_name);
        }
    }

    closedir(path);
    return 0;
   
}