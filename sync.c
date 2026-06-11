// sync.c
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

// ---------- 生产者消费者 ----------
#define BUFFER_SIZE 5
int buffer[BUFFER_SIZE];
int in = 0, out = 0;
sem_t empty, full;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void* producer(void* arg) {
    int id = *(int*)arg;
    for (int i = 0; i < 8; i++) {
        int item = rand() % 100;
        sem_wait(&empty);
        pthread_mutex_lock(&mutex);
        buffer[in] = item;
        printf("生产者%d 生产 %d 于位置 %d\n", id, item, in);
        in = (in + 1) % BUFFER_SIZE;
        pthread_mutex_unlock(&mutex);
        sem_post(&full);
        usleep(100000);
    }
    return NULL;
}

void* consumer(void* arg) {
    int id = *(int*)arg;
    for (int i = 0; i < 8; i++) {
        sem_wait(&full);
        pthread_mutex_lock(&mutex);
        int item = buffer[out];
        printf("消费者%d 消费 %d 从位置 %d\n", id, item, out);
        out = (out + 1) % BUFFER_SIZE;
        pthread_mutex_unlock(&mutex);
        sem_post(&empty);
        usleep(150000);
    }
    return NULL;
}

void producer_consumer() {
    sem_init(&empty, 0, BUFFER_SIZE);
    sem_init(&full, 0, 0);
    pthread_t pt[2], ct[2];
    int id1=1, id2=2;
    pthread_create(&pt[0], NULL, producer, &id1);
    pthread_create(&pt[1], NULL, producer, &id2);
    pthread_create(&ct[0], NULL, consumer, &id1);
    pthread_create(&ct[1], NULL, consumer, &id2);
    pthread_join(pt[0], NULL); pthread_join(pt[1], NULL);
    pthread_join(ct[0], NULL); pthread_join(ct[1], NULL);
    sem_destroy(&empty); sem_destroy(&full);
}

// ---------- 读者写者 ----------
sem_t rw_mutex;    // 写者互斥
sem_t mutex_readcount; // 保护readcount
int readcount = 0;

void* reader(void* arg) {
    int id = *(int*)arg;
    for (int i = 0; i < 5; i++) {
        sem_wait(&mutex_readcount);
        readcount++;
        if (readcount == 1) sem_wait(&rw_mutex); // 第一个读者锁住写者
        sem_post(&mutex_readcount);
        printf("读者%d 正在读取...\n", id);
        usleep(100000);
        sem_wait(&mutex_readcount);
        readcount--;
        if (readcount == 0) sem_post(&rw_mutex); // 最后一个读者释放写者
        sem_post(&mutex_readcount);
        usleep(200000);
    }
    return NULL;
}

void* writer(void* arg) {
    int id = *(int*)arg;
    for (int i = 0; i < 3; i++) {
        sem_wait(&rw_mutex);
        printf("写者%d 正在写入...\n", id);
        usleep(200000);
        sem_post(&rw_mutex);
        usleep(300000);
    }
    return NULL;
}

void reader_writer() {
    sem_init(&rw_mutex, 0, 1);
    sem_init(&mutex_readcount, 0, 1);
    pthread_t rt[3], wt[2];
    int id[3] = {1,2,3};
    for (int i = 0; i < 3; i++) pthread_create(&rt[i], NULL, reader, &id[i]);
    for (int i = 0; i < 2; i++) pthread_create(&wt[i], NULL, writer, &id[i]);
    for (int i = 0; i < 3; i++) pthread_join(rt[i], NULL);
    for (int i = 0; i < 2; i++) pthread_join(wt[i], NULL);
    sem_destroy(&rw_mutex); sem_destroy(&mutex_readcount);
}

// ---------- 哲学家进餐 (破坏循环等待: 偶数号先左后右，奇数号先右后左) ----------
#define N 5
sem_t chopsticks[N];

void* philosopher(void* arg) {
    int id = *(int*)arg;
    int left = id;
    int right = (id + 1) % N;
    // 破坏对称性
    if (id % 2 == 0) {
        sem_wait(&chopsticks[left]);
        sem_wait(&chopsticks[right]);
    } else {
        sem_wait(&chopsticks[right]);
        sem_wait(&chopsticks[left]);
    }
    printf("哲学家%d 正在进餐\n", id);
    usleep(200000);
    sem_post(&chopsticks[left]);
    sem_post(&chopsticks[right]);
    printf("哲学家%d 放下筷子\n", id);
    return NULL;
}

void dining_philosophers() {
    pthread_t phils[N];
    int ids[N];
    for (int i = 0; i < N; i++) sem_init(&chopsticks[i], 0, 1);
    for (int i = 0; i < N; i++) {
        ids[i] = i;
        pthread_create(&phils[i], NULL, philosopher, &ids[i]);
    }
    for (int i = 0; i < N; i++) pthread_join(phils[i], NULL);
    for (int i = 0; i < N; i++) sem_destroy(&chopsticks[i]);
}

void sync_module() {
    int choice;
    printf("进程同步问题:\n1.生产者消费者  2.读者写者  3.哲学家进餐\n");
    scanf("%d", &choice);
    switch(choice) {
        case 1: producer_consumer(); break;
        case 2: reader_writer(); break;
        case 3: dining_philosophers(); break;
    }
}