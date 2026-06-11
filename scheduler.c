// scheduler.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int id;
    int arrive;
    int burst;
    int remaining;
    int priority;      // 越小优先级越高
    int start;
    int finish;
    int turnaround;
    float weighted_tt;
    int done;
} PCB;

void input_pcb(PCB p[], int n) {
    printf("输入每个进程的到达时间、服务时间和优先级(0最高):\n");
    for (int i = 0; i < n; i++) {
        p[i].id = i + 1;
        printf("进程%d: ", i+1);
        scanf("%d %d %d", &p[i].arrive, &p[i].burst, &p[i].priority);
        p[i].remaining = p[i].burst;
        p[i].done = 0;
    }
}

void print_result(PCB p[], int n, const char* algo) {
    float total_tat = 0, total_wtat = 0;
    printf("\n--- %s 调度结果 ---\n", algo);
    printf("ID\t到达\t服务\t开始\t完成\t周转\t带权周转\n");
    for (int i = 0; i < n; i++) {
        printf("%d\t%d\t%d\t%d\t%d\t%d\t%.2f\n",
            p[i].id, p[i].arrive, p[i].burst,
            p[i].start, p[i].finish,
            p[i].turnaround, p[i].weighted_tt);
        total_tat += p[i].turnaround;
        total_wtat += p[i].weighted_tt;
    }
    printf("平均周转时间: %.2f\n", total_tat/n);
    printf("平均带权周转时间: %.2f\n", total_wtat/n);
}

void swap(PCB *a, PCB *b) {
    PCB t = *a; *a = *b; *b = t;
}

void sort_by_arrive(PCB p[], int n) {
    for (int i = 0; i < n-1; i++)
        for (int j = 0; j < n-i-1; j++)
            if (p[j].arrive > p[j+1].arrive) swap(&p[j], &p[j+1]);
}

void fcfs(PCB p[], int n) {
    PCB temp[10];
    memcpy(temp, p, sizeof(PCB)*n);
    sort_by_arrive(temp, n);
    int time = 0;
    for (int i = 0; i < n; i++) {
        if (time < temp[i].arrive) time = temp[i].arrive;
        temp[i].start = time;
        temp[i].finish = time + temp[i].burst;
        time = temp[i].finish;
        temp[i].turnaround = temp[i].finish - temp[i].arrive;
        temp[i].weighted_tt = (float)temp[i].turnaround / temp[i].burst;
    }
    print_result(temp, n, "FCFS");
}

void sjf(PCB p[], int n) {
    PCB temp[10];
    memcpy(temp, p, sizeof(PCB)*n);
    int time = 0, completed = 0;
    while (completed < n) {
        int idx = -1, min_burst = 9999;
        for (int i = 0; i < n; i++) {
            if (!temp[i].done && temp[i].arrive <= time && temp[i].burst < min_burst) {
                min_burst = temp[i].burst;
                idx = i;
            }
        }
        if (idx == -1) { time++; continue; }
        temp[idx].start = time;
        temp[idx].finish = time + temp[idx].burst;
        time = temp[idx].finish;
        temp[idx].turnaround = temp[idx].finish - temp[idx].arrive;
        temp[idx].weighted_tt = (float)temp[idx].turnaround / temp[idx].burst;
        temp[idx].done = 1;
        completed++;
    }
    print_result(temp, n, "SJF (非抢占)");
}

void rr(PCB p[], int n, int quantum) {
    PCB temp[10];
    memcpy(temp, p, sizeof(PCB)*n);
    int time = 0, completed = 0;
    int queue[100], front=0, rear=0;
    int in_queue[10] = {0};
    // 初始将所有到达时间为0的进程入队
    for (int i = 0; i < n; i++) {
        if (temp[i].arrive == 0) {
            queue[rear++] = i;
            in_queue[i] = 1;
        }
    }
    while (completed < n) {
        if (front == rear) { time++; continue; }
        int i = queue[front++];
        if (temp[i].remaining == temp[i].burst) temp[i].start = time;
        int run = temp[i].remaining < quantum ? temp[i].remaining : quantum;
        time += run;
        temp[i].remaining -= run;
        // 将在此期间到达的进程入队
        for (int j = 0; j < n; j++) {
            if (!in_queue[j] && temp[j].arrive > time-run && temp[j].arrive <= time) {
                queue[rear++] = j;
                in_queue[j] = 1;
            }
        }
        if (temp[i].remaining == 0) {
            temp[i].finish = time;
            temp[i].turnaround = temp[i].finish - temp[i].arrive;
            temp[i].weighted_tt = (float)temp[i].turnaround / temp[i].burst;
            completed++;
        } else {
            queue[rear++] = i; // 重新入队
        }
    }
    print_result(temp, n, "RR");
}

void priority_sched(PCB p[], int n) {
    PCB temp[10];
    memcpy(temp, p, sizeof(PCB)*n);
    int time = 0, completed = 0;
    while (completed < n) {
        int idx = -1, highest = 9999;
        for (int i = 0; i < n; i++) {
            if (!temp[i].done && temp[i].arrive <= time && temp[i].priority < highest) {
                highest = temp[i].priority;
                idx = i;
            }
        }
        if (idx == -1) { time++; continue; }
        temp[idx].start = time;
        temp[idx].finish = time + temp[idx].burst;
        time = temp[idx].finish;
        temp[idx].turnaround = temp[idx].finish - temp[idx].arrive;
        temp[idx].weighted_tt = (float)temp[idx].turnaround / temp[idx].burst;
        temp[idx].done = 1;
        completed++;
    }
    print_result(temp, n, "优先级调度");
}

void scheduling_module() {
    int n, choice, quantum;
    PCB p[10];
    printf("输入进程数量 (最多10): ");
    scanf("%d", &n);
    input_pcb(p, n);
    printf("选择调度算法:\n1.FCFS  2.SJF  3.RR  4.优先级\n");
    scanf("%d", &choice);
    switch(choice) {
        case 1: fcfs(p, n); break;
        case 2: sjf(p, n); break;
        case 3:
            printf("输入时间片大小: ");
            scanf("%d", &quantum);
            rr(p, n, quantum);
            break;
        case 4: priority_sched(p, n); break;
    }
}