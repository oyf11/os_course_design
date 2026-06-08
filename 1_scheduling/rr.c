#include <stdio.h>
#include <stdlib.h>

#define MAX_PROCESS 100

typedef struct {
    int pid;                // 进程ID
    double arrival;         // 到达时间
    double burst;           // 总服务时间需求
    double remaining;       // 剩余服务时间
    double finish;          // 完成时间
    double turnaround;      // 周转时间
    double weighted_turn;   // 带权周转时间
} Process;

// 简单的队列结构，存储进程索引
typedef struct {
    int data[MAX_PROCESS];
    int front, rear;
} Queue;

void initQueue(Queue *q) {
    q->front = 0;
    q->rear = -1;
}

int isEmpty(Queue *q) {
    return q->front > q->rear;
}

void enqueue(Queue *q, int val) {
    q->data[++q->rear] = val;
}

int dequeue(Queue *q) {
    return q->data[q->front++];
}

int main() {
    Process proc[MAX_PROCESS];
    int n, i, current_pid;
    double time_quantum;
    double current_time = 0;
    int completed = 0;
    int *remaining_burst;   // 剩余服务时间的快捷方式，也可以直接用 proc[i].remaining
    Queue ready_queue;
    int *in_queue;           // 标记进程是否已经在就绪队列中（避免重复入队）
    double total_turn = 0, total_weighted_turn = 0;

    printf("========== RR（时间片轮转）调度模拟 ==========\n");
    printf("请输入进程数量: ");
    scanf("%d", &n);

    // 输入进程参数
    for (i = 0; i < n; i++) {
        proc[i].pid = i + 1;
        printf("进程 P%d 到达时间: ", i + 1);
        scanf("%lf", &proc[i].arrival);
        printf("进程 P%d 服务时间: ", i + 1);
        scanf("%lf", &proc[i].burst);
        proc[i].remaining = proc[i].burst;
        proc[i].finish = 0;
        proc[i].turnaround = 0;
        proc[i].weighted_turn = 0;
    }

    printf("请输入时间片大小: ");
    scanf("%lf", &time_quantum);

    // 初始化队列和辅助数组
    initQueue(&ready_queue);
    in_queue = (int *)calloc(n, sizeof(int)); // 初始化为0

    // 将所有到达时间为0的进程加入队列
    for (i = 0; i < n; i++) {
        if (proc[i].arrival <= current_time) {
            enqueue(&ready_queue, i);
            in_queue[i] = 1;
        }
    }

    printf("\n调度顺序（时间片执行记录）：\n");
    printf("--------------------------------------------------\n");

    // RR 调度主循环
    while (completed < n) {
        // 如果就绪队列为空，则跳到下一个最早到达的进程
        if (isEmpty(&ready_queue)) {
            double next_arrival = 999999;
            for (i = 0; i < n; i++) {
                if (proc[i].remaining > 0 && proc[i].arrival < next_arrival) {
                    next_arrival = proc[i].arrival;
                }
            }
            current_time = next_arrival;
            // 将到达时间 <= current_time 的未完成进程加入队列
            for (i = 0; i < n; i++) {
                if (proc[i].remaining > 0 && proc[i].arrival <= current_time && !in_queue[i]) {
                    enqueue(&ready_queue, i);
                    in_queue[i] = 1;
                }
            }
            continue;
        }

        // 取出队首进程
        int idx = dequeue(&ready_queue);
        in_queue[idx] = 0;   // 移出队列标记

        // 执行一个时间片
        double exec_time = (proc[idx].remaining < time_quantum) ? proc[idx].remaining : time_quantum;

        // 输出执行片段
        printf("时刻 %.2f - %.2f : 执行进程 P%d (剩余 %.2f -> %.2f)\n",
               current_time, current_time + exec_time,
               proc[idx].pid, proc[idx].remaining, proc[idx].remaining - exec_time);

        current_time += exec_time;
        proc[idx].remaining -= exec_time;

        // 检查是否有新进程在此执行期间到达（即在 current_time 之前到达）
        for (i = 0; i < n; i++) {
            if (proc[i].remaining > 0 && proc[i].arrival <= current_time && !in_queue[i] && i != idx) {
                enqueue(&ready_queue, i);
                in_queue[i] = 1;
            }
        }

        // 如果当前进程还未完成，则放回队列尾部
        if (proc[idx].remaining > 0) {
            enqueue(&ready_queue, idx);
            in_queue[idx] = 1;
        } else {
            // 进程已完成
            completed++;
            proc[idx].finish = current_time;
            proc[idx].turnaround = proc[idx].finish - proc[idx].arrival;
            proc[idx].weighted_turn = proc[idx].turnaround / proc[idx].burst;
            total_turn += proc[idx].turnaround;
            total_weighted_turn += proc[idx].weighted_turn;
        }
    }

    printf("--------------------------------------------------\n");
    printf("\n最终结果：\n");
    printf("进程\t到达时间\t服务时间\t完成时间\t周转时间\t带权周转时间\n");
    for (i = 0; i < n; i++) {
        printf("P%d\t%.2f\t\t%.2f\t\t%.2f\t\t%.2f\t\t%.2f\n",
               proc[i].pid, proc[i].arrival, proc[i].burst,
               proc[i].finish, proc[i].turnaround, proc[i].weighted_turn);
    }
    printf("\n平均周转时间: %.3f\n", total_turn / n);
    printf("平均带权周转时间: %.3f\n", total_weighted_turn / n);

    free(in_queue);
    return 0;
}
