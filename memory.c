// memory.c
#include <stdio.h>
#include <stdlib.h>

// ---------- 动态分区 ----------
typedef struct FreeBlock {
    int start;
    int size;
    struct FreeBlock *next;
} FreeBlock;

FreeBlock *free_head = NULL;
int mem_total;

void init_memory(int total) {
    mem_total = total;
    free_head = (FreeBlock*)malloc(sizeof(FreeBlock));
    free_head->start = 0;
    free_head->size = total;
    free_head->next = NULL;
}

void print_memory() {
    FreeBlock *p = free_head;
    printf("空闲分区链: ");
    while (p) {
        printf("[%d, %d] -> ", p->start, p->start + p->size - 1);
        p = p->next;
    }
    printf("NULL\n");
}

int allocate_ff(int size) {
    FreeBlock *p = free_head, *prev = NULL;
    while (p) {
        if (p->size >= size) {
            int addr = p->start;
            if (p->size == size) { // 整块分配
                if (prev) prev->next = p->next;
                else free_head = p->next;
                free(p);
            } else { // 切割
                p->start += size;
                p->size -= size;
            }
            printf("首次适应分配 %d 字节于地址 %d\n", size, addr);
            return addr;
        }
        prev = p;
        p = p->next;
    }
    printf("分配失败: 没有足够空间\n");
    return -1;
}

int allocate_bf(int size) {
    FreeBlock *p = free_head, *best = NULL, *best_prev = NULL;
    FreeBlock *prev = NULL, *prev_best = NULL;
    while (p) {
        if (p->size >= size && (!best || p->size < best->size)) {
            best = p;
            prev_best = prev;
        }
        prev = p;
        p = p->next;
    }
    if (!best) {
        printf("分配失败\n");
        return -1;
    }
    int addr = best->start;
    if (best->size == size) {
        if (prev_best) prev_best->next = best->next;
        else free_head = best->next;
        free(best);
    } else {
        best->start += size;
        best->size -= size;
    }
    printf("最佳适应分配 %d 字节于地址 %d\n", size, addr);
    return addr;
}

void free_memory(int start, int size) {
    // 简化为直接插入并合并，未完全实现合并逻辑，仅示意
    FreeBlock *new_node = (FreeBlock*)malloc(sizeof(FreeBlock));
    new_node->start = start;
    new_node->size = size;
    new_node->next = free_head;
    free_head = new_node;
    printf("释放 %d 字节从地址 %d\n", size, start);
}
void partition_module() {
    int total, choice, size, addr;
    printf("输入内存总大小: ");
    scanf("%d", &total);
    init_memory(total);
    while (1) {
        printf("\n1.首次适应分配  2.最佳适应分配  3.释放  4.显示空闲区  0.返回\n");
        scanf("%d", &choice);
        if (choice == 0) break;
        switch(choice) {
            case 1:
                printf("分配大小: "); scanf("%d", &size);
                allocate_ff(size);
                print_memory();
                break;
            case 2:
                printf("分配大小: "); scanf("%d", &size);
                allocate_bf(size);
                print_memory();
                break;
            case 3:
                printf("释放起始地址和大小: "); scanf("%d %d", &addr, &size);
                free_memory(addr, size);
                print_memory();
                break;
            case 4:
                print_memory();
                break;
        }
    }
}
// ---------- 页面置换 ----------
void fifo_page(int pages[], int n, int frames) {
    int *frame = malloc(frames * sizeof(int));
    int ptr = 0, faults = 0;
    for (int i = 0; i < frames; i++) frame[i] = -1;

    for (int i = 0; i < n; i++) {
        int found = 0;
        for (int j = 0; j < frames; j++) {
            if (frame[j] == pages[i]) { found = 1; break; }
        }
        if (!found) {
            frame[ptr] = pages[i];
            ptr = (ptr + 1) % frames;
            faults++;
            printf("缺页: %d, 内存: ", pages[i]);
        } else {
            printf("命中: %d, 内存: ", pages[i]);
        }
        for (int j = 0; j < frames; j++) printf("%d ", frame[j]);
        printf("\n");
    }
    printf("FIFO 缺页次数: %d, 缺页率: %.2f%%\n", faults, (float)faults/n*100);
    free(frame);
}

void lru_page(int pages[], int n, int frames) {
    int *frame = malloc(frames * sizeof(int));
    int *time = malloc(frames * sizeof(int));
    int faults = 0, counter = 0;
    for (int i = 0; i < frames; i++) { frame[i] = -1; time[i] = 0; }

    for (int i = 0; i < n; i++) {
        counter++;
        int found = 0;
        for (int j = 0; j < frames; j++) {
            if (frame[j] == pages[i]) {
                found = 1;
                time[j] = counter;
                break;
            }
        }
        if (!found) {
            int lru = 0;
            for (int j = 1; j < frames; j++) {
                if (time[j] < time[lru]) lru = j;
            }
            frame[lru] = pages[i];
            time[lru] = counter;
            faults++;
            printf("缺页: %d, 内存: ", pages[i]);
        } else {
            printf("命中: %d, 内存: ", pages[i]);
        }
        for (int j = 0; j < frames; j++) printf("%d ", frame[j]);
        printf("\n");
    }
    printf("LRU 缺页次数: %d, 缺页率: %.2f%%\n", faults, (float)faults/n*100);
    free(frame); free(time);
}
void page_module() {
    int n, frames, choice;
    printf("输入页面访问序列长度: ");
    scanf("%d", &n);
    int *pages = (int*)malloc(n * sizeof(int));
    if (pages == NULL) {
        printf("内存分配失败\n");
        return;
    }

    printf("输入页面引用串: ");
    for (int i = 0; i < n; i++)
        scanf("%d", &pages[i]);

    printf("输入内存帧数: ");
    scanf("%d", &frames);
    printf("1.FIFO  2.LRU\n");
    scanf("%d", &choice);

    if (choice == 1)
        fifo_page(pages, n, frames);
    else
        lru_page(pages, n, frames);

    free(pages); 
}
void memory_module() {
    int c;
    printf("\n内存管理子模块:\n1.动态分区  2.页面置换\n");
    scanf("%d", &c);
    if (c == 1) partition_module();
    else page_module();
}