#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define N 5               // 哲学家数量
#define EAT_TIMES 2       // 每个哲学家吃饭次数（避免无限循环）

sem_t forks[N];           // 每根筷子的信号量（初始为1）
sem_t max_allowed;        // 最多允许 N-1 人同时拿筷子（防止死锁）
pthread_t philosophers[N];

void *philosopher(void *arg) {
    int id = *(int *)arg;
    int left = id;                // 左边筷子编号
    int right = (id + 1) % N;     // 右边筷子编号

    for (int i = 0; i < EAT_TIMES; i++) {
        // 思考
        printf("哲学家 %d 正在思考\n", id+1);
        usleep(rand() % 1000000);

        // 拿起筷子前，先进入“允许就餐”名额（最多 N-1 人同时拿）
        sem_wait(&max_allowed);

        // 拿起左边筷子
        sem_wait(&forks[left]);
        printf("哲学家 %d 拿起了左边筷子 %d\n", id+1, left+1);
        // 拿起右边筷子
        sem_wait(&forks[right]);
        printf("哲学家 %d 拿起了右边筷子 %d\n", id+1, right+1);

        // 吃饭
        printf("哲学家 %d 开始吃饭\n", id+1);
        usleep(rand() % 1000000);
        printf("哲学家 %d 结束吃饭\n", id+1);

        // 放下右边筷子
        sem_post(&forks[right]);
        printf("哲学家 %d 放下了右边筷子 %d\n", id+1, right+1);
        // 放下左边筷子
        sem_post(&forks[left]);
        printf("哲学家 %d 放下了左边筷子 %d\n", id+1, left+1);

        // 释放一个就餐名额
        sem_post(&max_allowed);
    }
    return NULL;
}

int main() {
    int ids[N];
    srand(time(NULL));

    // 初始化信号量
    for (int i = 0; i < N; i++)
        sem_init(&forks[i], 0, 1);   // 每根筷子初始可用
    sem_init(&max_allowed, 0, N-1);  // 最多允许 N-1 人同时拿筷子

    // 创建哲学家线程
    for (int i = 0; i < N; i++) {
        ids[i] = i;
        pthread_create(&philosophers[i], NULL, philosopher, &ids[i]);
    }

    // 等待所有哲学家结束
    for (int i = 0; i < N; i++)
        pthread_join(philosophers[i], NULL);

    // 销毁信号量
    for (int i = 0; i < N; i++)
        sem_destroy(&forks[i]);
    sem_destroy(&max_allowed);

    return 0;
}
