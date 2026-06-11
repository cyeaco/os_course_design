// extended.c —— 六大扩展功能（分模块独立，完全匹配基础代码）
// 编译：gcc main.c scheduler.c memory.c sync.c filesystem.c extended.c -o os_design -lpthread

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <ctype.h>

/* ========== 基础类型定义（与 scheduler.c / filesystem.c 保持一致）========== */
typedef struct {
    int id, arrive, burst, remaining, priority, start, finish, turnaround, done;
    float weighted_tt;
} PCB;

typedef struct FSNode {
    char name[32];
    int is_dir;
    int size;
    struct FSNode *parent;
    struct FSNode *children[16];
    int child_count;
} FSNode;

/* ========== 外部函数声明（均来自基础模块）========== */
// 调度模块
extern void input_pcb(PCB p[], int n);
extern void fcfs(PCB p[], int n);
extern void sjf(PCB p[], int n);
extern void rr(PCB p[], int n, int quantum);
extern void priority_sched(PCB p[], int n);

// 内存模块
extern void init_memory(int total);
extern int  allocate_ff(int size);
extern int  allocate_bf(int size);
extern void free_memory(int start, int size);
extern void print_memory();
extern void fifo_page(int pages[], int n, int frames);
extern void lru_page(int pages[], int n, int frames);

// 文件系统模块
extern void init_fs();
extern void list_dir(FSNode *dir);
extern void mkdir_fs(const char *name);
extern void touch_fs(const char *name);
extern void rm_fs(const char *name);
extern void cd_fs(const char *path);
extern void print_tree();
extern FSNode *cwd;       // 当前工作目录

// 并发模块（生产者消费者）
extern void producer_consumer();


/* ========================= 功能1：微型操作系统设计 ========================= */
static void mini_os_shell() {
    #define M1_MAX_PROC 20
    #define M1_MEM_SIZE 1024

    typedef struct {
        int pid; char name[32]; int priority; int mem_need; int mem_start; int state;
    } M1PCB;
    typedef struct M1FreeBlock { int start, size; struct M1FreeBlock *next; } M1FreeBlock;

    M1PCB proc_table[M1_MAX_PROC];
    int proc_count = 0;
    M1FreeBlock *free_list = NULL;

    void m1_init_mem() {
        free_list = (M1FreeBlock*)malloc(sizeof(M1FreeBlock));
        free_list->start = 0; free_list->size = M1_MEM_SIZE; free_list->next = NULL;
    }
    int m1_alloc(int size) {
        M1FreeBlock *p = free_list, *prev = NULL;
        while (p) {
            if (p->size >= size) {
                int addr = p->start;
                if (p->size == size) {
                    if (prev) prev->next = p->next; else free_list = p->next;
                    free(p);
                } else {
                    p->start += size; p->size -= size;
                }
                return addr;
            }
            prev = p; p = p->next;
        }
        return -1;
    }
    void m1_free(int start, int size) {
        M1FreeBlock *n = (M1FreeBlock*)malloc(sizeof(M1FreeBlock));
        n->start = start; n->size = size; n->next = free_list; free_list = n;
    }
    void m1_create(const char *name, int pri, int mem) {
        if (proc_count >= M1_MAX_PROC) { printf("进程表已满\n"); return; }
        int addr = m1_alloc(mem);
        if (addr == -1) { printf("内存不足\n"); return; }
        M1PCB *p = &proc_table[proc_count];
        p->pid = proc_count + 1; strcpy(p->name, name); p->priority = pri;
        p->mem_need = mem; p->mem_start = addr; p->state = 1;   // 1 = 就绪
        proc_count++;
        printf("创建进程 %s (PID=%d, 优先级=%d, 内存=%d)\n", name, p->pid, pri, mem);
    }
    void m1_schedule() {
        printf("\n--- 微型 OS 调度 ---\n");
        int finished = 0;
        while (finished < proc_count) {
            int idx = -1, high = 999;
            for (int i = 0; i < proc_count; i++)
                if (proc_table[i].state == 1 && proc_table[i].priority < high) {
                    high = proc_table[i].priority; idx = i;
                }
            if (idx == -1) break;
            M1PCB *p = &proc_table[idx]; p->state = 2;
            printf("运行 %s (PID=%d)\n", p->name, p->pid);
            usleep(300000);
            p->state = 3;
            printf("进程 %s 结束\n", p->name);
            m1_free(p->mem_start, p->mem_need);
            finished++;
        }
        proc_count = 0;   // 进程表清空，可重新创建
    }
    void m1_ps() {
        printf("PID\t名称\t优先级\t内存地址\n");
        for (int i = 0; i < proc_count; i++)
            printf("%d\t%s\t%d\t%d\n", proc_table[i].pid, proc_table[i].name,
                   proc_table[i].priority, proc_table[i].mem_start);
    }

    m1_init_mem();
    char cmd[20], a1[32]; int pr, me;
    printf("\n====== 微型操作系统 Shell ======\n");
    printf("命令: create <名> <优先级> <内存> | schedule | ps | ls | mkdir | touch | rm | cd | tree | exit\n");
    while (1) {
        printf("miniOS> ");
        scanf("%s", cmd); while (getchar() != '\n');
        if (!strcmp(cmd, "create")) {
            scanf("%s %d %d", a1, &pr, &me); while (getchar() != '\n');
            m1_create(a1, pr, me);
        }
        else if (!strcmp(cmd, "schedule")) m1_schedule();
        else if (!strcmp(cmd, "ps")) m1_ps();
        else if (!strcmp(cmd, "ls")) list_dir(cwd);
        else if (!strcmp(cmd, "mkdir")) {
            scanf("%s", a1); while (getchar() != '\n'); mkdir_fs(a1);
        }
        else if (!strcmp(cmd, "touch")) {
            scanf("%s", a1); while (getchar() != '\n'); touch_fs(a1);
        }
        else if (!strcmp(cmd, "rm")) {
            scanf("%s", a1); while (getchar() != '\n'); rm_fs(a1);
        }
        else if (!strcmp(cmd, "cd")) {
            scanf("%s", a1); while (getchar() != '\n'); cd_fs(a1);
        }
        else if (!strcmp(cmd, "tree")) print_tree();
        else if (!strcmp(cmd, "exit")) break;
        else printf("未知命令\n");
    }
}

/* ========================= 功能2：简易内核实现 ========================= */
static void kernel_shell() {
    printf("\n====== 简易内核演示 ======\n");
    printf("内核启动，创建3个任务并轮转执行6次...\n");

    void task1() { printf("任务1: 打印系统信息\n"); usleep(200000); }
    void task2() { printf("任务2: 计算 1+2 = %d\n", 1+2); usleep(200000); }
    void task3() { printf("任务3: 列出当前目录\n"); list_dir(cwd); usleep(200000); }

    typedef void (*TaskFunc)();
    typedef struct { int id; TaskFunc func; } Task;
    Task tasks[3] = { {1, task1}, {2, task2}, {3, task3} };
    int current = 0;
    for (int i = 0; i < 6; i++) {
        printf("内核切换至任务 %d\n", tasks[current].id);
        tasks[current].func();
        current = (current + 1) % 3;
    }
    printf("内核演示结束，按任意键返回...\n");
    while (getchar() != '\n');   // 等待用户按下回车
}

/* ========================= 功能3：大模型驱动的智能 OS 原型 ========================= */
static void ai_os_shell() {
    printf("\n====== 大模型驱动的智能 OS 原型 ======\n");
    printf("你可以用自然语言下命令，例如：\n");
    printf("  - 创建一个叫test的高优先级进程，内存100\n");
    printf("  - 查看进程表\n");
    printf("  - 列出文件\n");
    printf("  - 退出\n");

    #define AI_MAX 10
    typedef struct { int pid; char name[32]; int pri; } AIProc;
    AIProc ai_procs[AI_MAX]; int ai_count = 0;

    void ai_create(const char *name, int pri) {
        if (ai_count >= AI_MAX) { printf("进程表满\n"); return; }
        ai_procs[ai_count].pid = ai_count + 1;
        strcpy(ai_procs[ai_count].name, name);
        ai_procs[ai_count].pri = pri;
        ai_count++;
        printf("[AI] 已创建进程 %s ，优先级 = %d\n", name, pri);
    }
    void ai_ps() {
        printf("PID\t名称\t优先级\n");
        for (int i = 0; i < ai_count; i++)
            printf("%d\t%s\t%d\n", ai_procs[i].pid, ai_procs[i].name, ai_procs[i].pri);
    }

    char input[256];
    // 清除可能残留的换行符
    while (getchar() != '\n');
    while (1) {
        printf("AI> ");
        if (fgets(input, 256, stdin) == NULL) break;
        input[strcspn(input, "\n")] = 0;
        if (strstr(input, "退出") && strlen(input) <= 4) break;

        char name[32] = "default"; int pri = 1, mem = 64;
        if (strstr(input, "创建") && strstr(input, "进程")) {
            if (strstr(input, "高优先级")) pri = 0;
            if (strstr(input, "低优先级")) pri = 3;
            if (strstr(input, "内存")) sscanf(strstr(input, "内存") + 4, "%d", &mem);
            if (strstr(input, "叫")) sscanf(strstr(input, "叫") + 3, "%s", name);
            ai_create(name, pri);
        }
        else if (strstr(input, "进程表") || strstr(input, "ps")) ai_ps();
        else if (strstr(input, "列出文件") || strstr(input, "ls")) list_dir(cwd);
        else if (strstr(input, "创建目录")) { mkdir_fs("ai_dir"); printf("目录 ai_dir 已创建\n"); }
        else if (strstr(input, "创建文件")) { touch_fs("ai_file"); printf("文件 ai_file 已创建\n"); }
        else if (strstr(input, "删除")) { rm_fs("ai_file"); printf("已尝试删除 ai_file\n"); }
        else printf("AI 不理解你的指令，请重新表达。\n");
    }
}

/* ========================= 功能4：自学习型智能 OS 原型 ========================= */
static void learning_shell() {
    printf("\n====== 自学习调度原型 ======\n");
    #define LRN_MAX 10
    typedef struct { int pid; int static_pri; int dynamic_pri; int wait_time; int burst; } LrnPCB;
    LrnPCB procs[LRN_MAX]; int count = 0;

    printf("输入进程数量: ");
    int n; scanf("%d", &n); while (getchar() != '\n');
    for (int i = 0; i < n; i++) {
        int pri, burst;
        printf("进程%d 静态优先级(0最高) 运行时间: ", i+1);
        scanf("%d %d", &pri, &burst); while (getchar() != '\n');
        procs[i].pid = i+1;
        procs[i].static_pri = pri;
        procs[i].dynamic_pri = pri;
        procs[i].wait_time = 0;
        procs[i].burst = burst;
        count++;
    }

    for (int round = 1; round <= 3; round++) {
        printf("\n--- 第%d轮调度 ---\n", round);
        // 更新动态优先级：等待越久优先级提升越大
        for (int i = 0; i < count; i++) {
            procs[i].wait_time += procs[i].burst;
            procs[i].dynamic_pri = procs[i].static_pri - procs[i].wait_time / 3;
            if (procs[i].dynamic_pri < 0) procs[i].dynamic_pri = 0;
        }
        // 简单冒泡排序（按动态优先级升序，即优先级高的在前）
        for (int i = 0; i < count - 1; i++)
            for (int j = 0; j < count - i - 1; j++)
                if (procs[j].dynamic_pri > procs[j+1].dynamic_pri) {
                    LrnPCB tmp = procs[j]; procs[j] = procs[j+1]; procs[j+1] = tmp;
                }
        // 执行
        for (int i = 0; i < count; i++) {
            printf("执行进程%d (静优=%d, 动优=%d, 等待时间=%d)\n",
                   procs[i].pid, procs[i].static_pri, procs[i].dynamic_pri, procs[i].wait_time);
            usleep(200000);
        }
    }
    printf("自学习调度演示结束，按任意键返回...\n");
    while (getchar() != '\n');
}

/* ========================= 功能5：编译器与操作系统协同实验 ========================= */
static void compiler_shell() {
    printf("\n====== 编译器与OS协同实验 ======\n");
    printf("请输入一行指令（以分号分隔），如: MOV R0,10; ADD R1,R0,5; PRINT R1; HALT\n");
    printf("指令> ");

    typedef enum { MOV, ADD, PRINT, HALT } OpCode;
    typedef struct { OpCode op; int src, dst, imm; } Instr;
    Instr prog[20]; int plen = 0; int regs[4] = {0};

    char code[256];
    // 注意：这里不再调用 while(getchar()!='\n')
    fgets(code, 256, stdin);
    code[strcspn(code, "\n")] = 0;

    char *tok = strtok(code, ";");
    while (tok != NULL) {
        while (isspace(*tok)) tok++;
        char op[10]; int a, b, c;
        if (sscanf(tok, "%s", op) == 1) {
            if (strcmp(op, "MOV") == 0) {
                sscanf(tok, "MOV R%d, %d", &a, &b);  // 格式支持逗号前后有空格
                prog[plen++] = (Instr){MOV, a, 0, b};
            } else if (strcmp(op, "ADD") == 0) {
                sscanf(tok, "ADD R%d,R%d,%d", &a, &b, &c);
                prog[plen++] = (Instr){ADD, a, b, c};
            } else if (strcmp(op, "PRINT") == 0) {
                sscanf(tok, "PRINT R%d", &a);
                prog[plen++] = (Instr){PRINT, a, 0, 0};
            } else if (strcmp(op, "HALT") == 0) {
                prog[plen++] = (Instr){HALT, 0, 0, 0};
            }
        }
        tok = strtok(NULL, ";");
    }

    printf("编译完成，共 %d 条指令。开始执行:\n", plen);
    int pc = 0;
    while (pc < plen) {
        Instr I = prog[pc];
        switch (I.op) {
            case MOV:
                regs[I.src] = I.imm;
                printf("  MOV R%d, %d\n", I.src, I.imm);
                break;
            case ADD:
                regs[I.src] = regs[I.dst] + I.imm;
                printf("  ADD R%d = R%d + %d -> %d\n", I.src, I.dst, I.imm, regs[I.src]);
                break;
            case PRINT:
                printf("  输出 R%d = %d\n", I.src, regs[I.src]);
                break;
            case HALT:
                printf("  停机\n"); return;
        }
        pc++;
    }
    printf("执行完毕，按任意键返回...\n");
    while (getchar() != '\n');   // 这里保留，用来停住屏幕
}
/* ========================= 功能6：综合系统软件项目开发 ========================= */
static void project_shell() {
    printf("\n====== 综合系统软件项目（集成基础模块） ======\n");
    int sub;
    while (1) {
        printf("\n1.进程调度演示  2.内存管理演示  3.文件系统操作  4.并发演示  0.返回\n选择: ");
        scanf("%d", &sub); while (getchar() != '\n');
        if (sub == 1) {
            PCB p[5]; int n;
            printf("输入进程数: "); scanf("%d", &n); while (getchar() != '\n');
            input_pcb(p, n);
            printf("选择算法 1.FCFS 2.SJF 3.RR 4.优先级: ");
            int alg; scanf("%d", &alg); while (getchar() != '\n');
            if (alg == 1) fcfs(p, n);
            else if (alg == 2) sjf(p, n);
            else if (alg == 3) { int q; printf("时间片:"); scanf("%d", &q); rr(p, n, q); }
            else priority_sched(p, n);
        }
        else if (sub == 2) {
            init_memory(1024);
            printf("1.首次适应 2.最佳适应 3.页面置换: ");
            int ch; scanf("%d", &ch); while (getchar() != '\n');
            if (ch == 3) {
                int pages[] = {7,0,1,2,0,3,0,4,2,3,0,3,2}; int len = 13;
                printf("1.FIFO 2.LRU: "); int alg2; scanf("%d", &alg2); while (getchar() != '\n');
                if (alg2 == 1) fifo_page(pages, len, 3);
                else lru_page(pages, len, 3);
            } else {
                int op, size, addr;
                while (1) {
                    printf("1.分配 2.释放 0.返回: ");
                    scanf("%d", &op); while (getchar() != '\n');
                    if (op == 0) break;
                    if (op == 1) {
                        printf("大小: "); scanf("%d", &size); while (getchar() != '\n');
                        if (ch == 1) addr = allocate_ff(size);
                        else addr = allocate_bf(size);
                        if (addr >= 0) printf("分配成功，地址=%d\n", addr);
                        print_memory();
                    } else {
                        printf("起始地址 大小: "); scanf("%d %d", &addr, &size); while (getchar() != '\n');
                        free_memory(addr, size); print_memory();
                    }
                }
            }
        }
        else if (sub == 3) {
            char cmd[20], a[32];
            printf("文件系统 (ls,mkdir,touch,rm,cd,tree,exit)\n");
            while (1) {
                printf("fs> "); scanf("%s", cmd); while (getchar() != '\n');
                if (!strcmp(cmd, "ls")) list_dir(cwd);
                else if (!strcmp(cmd, "mkdir")) {
                    scanf("%s", a); while (getchar() != '\n'); mkdir_fs(a);
                }
                else if (!strcmp(cmd, "touch")) {
                    scanf("%s", a); while (getchar() != '\n'); touch_fs(a);
                }
                else if (!strcmp(cmd, "rm")) {
                    scanf("%s", a); while (getchar() != '\n'); rm_fs(a);
                }
                else if (!strcmp(cmd, "cd")) {
                    scanf("%s", a); while (getchar() != '\n'); cd_fs(a);
                }
                else if (!strcmp(cmd, "tree")) print_tree();
                else if (!strcmp(cmd, "exit")) break;
                else printf("未知命令\n");
            }
        }
        else if (sub == 4) {
            producer_consumer();
        }
        else if (sub == 0) break;
    }
}

/* ========================= 扩展菜单入口 ========================= */
void extended_menu() {
    // 确保文件系统已初始化（只一次）
    static int fs_initialized = 0;
    if (!fs_initialized) {
        init_fs();
        fs_initialized = 1;
    }

    int choice;
    while (1) {
        printf("\n===== 系统创新与综合设计 =====\n");
        printf("1. 微型操作系统设计\n");
        printf("2. 简易内核实现\n");
        printf("3. 大模型驱动的智能操作系统原型\n");
        printf("4. 自学习型的智能操作系统原型\n");
        printf("5. 编译器与操作系统协同实验\n");
        printf("6. 综合系统软件项目开发\n");
        printf("0. 返回主菜单\n");
        printf("请选择: ");
        scanf("%d", &choice);
        while (getchar() != '\n');   // 清除换行符

        switch (choice) {
            case 1: mini_os_shell(); break;
            case 2: kernel_shell(); break;
            case 3: ai_os_shell(); break;
            case 4: learning_shell(); break;
            case 5: compiler_shell(); break;
            case 6: project_shell(); break;
            case 0: return;
            default: printf("无效选择，请重试\n");
        }
    }
}