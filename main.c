#include <stdio.h>
#include <stdlib.h>

void init_fs();               // 来自 filesystem.c
void scheduling_module();     // 来自 scheduler.c
void memory_module();         // 来自 memory.c
void sync_module();           // 来自 sync.c
void filesystem_module();     // 来自 filesystem.c
void extended_menu();         // 来自 extended.c

int main() {
    init_fs();   // 提前初始化文件系统，确保 root、cwd 等全局变量可用
    int choice;
    while (1) {
        printf("\n===== 操作系统课程设计 =====\n");
        printf("1. 处理机调度\n");
        printf("2. 内存管理\n");
        printf("3. 进程同步\n");
        printf("4. 文件系统\n");
        printf("5. 系统创新与综合设计（扩展）\n");
        printf("0. 退出\n");
        printf("请选择: ");
        scanf("%d", &choice);
        while (getchar() != '\n');   // 清除换行符
        switch (choice) {
            case 1: scheduling_module(); break;
            case 2: memory_module(); break;
            case 3: sync_module(); break;
            case 4: filesystem_module(); break;
            case 5: extended_menu(); break;
            case 0: exit(0);
            default: printf("无效选择，请重试\n");
        }
    }
    return 0;
}