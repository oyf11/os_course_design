#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define BUFFER_SIZE 5   // 缓冲区大小
#define MAX_ITEMS 10    // 生产/消费的总次数（可根据需要调整）

int buffer[BUFFER_SIZE];
int in = 0, out = 0;    // 生产位置和消费位置

sem_t empty;            // 空槽位数
sem_t full;             // 满槽位数
pthread_mutex_t mutex;  // 保护缓冲区的互斥锁

void *producer(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < MAX_ITEMS; i++) {
        int item = rand() % 100;   // 随机生产一个物品

        sem_wait(&empty);          // 等待有空槽
        pthread_mutex_lock(&mutex);

        // 生产
        buffer[in] = item;
        printf("生产者 %d 生产了 %d，放入位置 %d\n", id, item, in);
        in = (in + 1) % BUFFER_SIZE;

        pthread_mutex_unlock(&mutex);
        sem_post(&full);           // 增加一个满槽

        sleep(rand() % 2);         // 模拟生产耗时
    }
    return NULL;
}

void *consumer(void *arg) {
    int id = *(int *)arg;
    for (int i = 0; i < MAX_ITEMS; i++) {
        sem_wait(&full);           // 等待有满槽
        pthread_mutex_lock(&mutex);

        // 消费
        int item = buffer[out];
        printf("消费者 %d 消费了 %d，从位置 %d\n", id, item, out);
        out = (out + 1) % BUFFER_SIZE;

        pthread_mutex_unlock(&mutex);
        sem_post(&empty);          // 增加一个空槽

        sleep(rand() % 3);         // 模拟消费耗时
    }
    return NULL;
}

int main() {
    pthread_t prod_threads[2], cons_threads[2];
    int prod_id[2] = {1, 2};
    int cons_id[2] = {1, 2};

    // 初始化同步量
    sem_init(&empty, 0, BUFFER_SIZE);
    sem_init(&full, 0, 0);
    pthread_mutex_init(&mutex, NULL);

    // 创建生产者线程
    for (int i = 0; i < 2; i++)
        pthread_create(&prod_threads[i], NULL, producer, &prod_id[i]);

    // 创建消费者线程
    for (int i = 0; i < 2; i++)
        pthread_create(&cons_threads[i], NULL, consumer, &cons_id[i]);

    // 等待线程结束
    for (int i = 0; i < 2; i++)
        pthread_join(prod_threads[i], NULL);
    for (int i = 0; i < 2; i++)
        pthread_join(cons_threads[i], NULL);

    // 销毁信号量和互斥锁
    sem_destroy(&empty);
    sem_destroy(&full);
    pthread_mutex_destroy(&mutex);

    return 0;
}
