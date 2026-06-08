#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define READERS_COUNT 3   // 读者线程数
#define WRITERS_COUNT 2   // 写者线程数
#define MAX_READ_TIMES 3  // 每个读者最多读几次
#define MAX_WRITE_TIMES 2 // 每个写者最多写几次

int shared_data = 0;      // 共享数据
int readers = 0;          // 当前正在读的读者数量

pthread_mutex_t mutex;    // 保护 readers 计数器的互斥锁
sem_t write_sem;          // 写者互斥信号量（同时只允许一个写者，且与读者互斥）

void *reader(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < MAX_READ_TIMES; i++) {
        // 进入读临界区前，增加读者计数
        pthread_mutex_lock(&mutex);
        readers++;
        if (readers == 1) {
            // 第一个读者阻止写者
            sem_wait(&write_sem);
        }
        pthread_mutex_unlock(&mutex);

        // 读取共享数据
        printf("读者 %d 读取数据: %d\n", id, shared_data);
        usleep(rand() % 500000); // 模拟读操作耗时

        // 退出读临界区，减少读者计数
        pthread_mutex_lock(&mutex);
        readers--;
        if (readers == 0) {
            // 最后一个读者允许写者
            sem_post(&write_sem);
        }
        pthread_mutex_unlock(&mutex);

        usleep(rand() % 1000000); // 模拟读后思考时间
    }
    return NULL;
}

void *writer(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < MAX_WRITE_TIMES; i++) {
        // 写者等待信号量（与读者互斥，且写者之间互斥）
        sem_wait(&write_sem);

        // 修改共享数据
        int new_val = rand() % 100;
        printf("写者 %d 修改数据: %d -> %d\n", id, shared_data, new_val);
        shared_data = new_val;
        usleep(rand() % 800000); // 模拟写操作耗时

        sem_post(&write_sem);

        usleep(rand() % 1000000); // 模拟写后思考时间
    }
    return NULL;
}

int main() {
    pthread_t readers[READERS_COUNT], writers[WRITERS_COUNT];
    int reader_ids[READERS_COUNT], writer_ids[WRITERS_COUNT];

    // 初始化同步量
    pthread_mutex_init(&mutex, NULL);
    sem_init(&write_sem, 0, 1); // 初始为1，允许一个写者或第一个读者进入

    // 创建读者线程
    for (int i = 0; i < READERS_COUNT; i++) {
        reader_ids[i] = i + 1;
        pthread_create(&readers[i], NULL, reader, &reader_ids[i]);
    }
    // 创建写者线程
    for (int i = 0; i < WRITERS_COUNT; i++) {
        writer_ids[i] = i + 1;
        pthread_create(&writers[i], NULL, writer, &writer_ids[i]);
    }

    // 等待所有线程结束
    for (int i = 0; i < READERS_COUNT; i++)
        pthread_join(readers[i], NULL);
    for (int i = 0; i < WRITERS_COUNT; i++)
        pthread_join(writers[i], NULL);

    // 销毁同步量
    pthread_mutex_destroy(&mutex);
    sem_destroy(&write_sem);

    return 0;
}
