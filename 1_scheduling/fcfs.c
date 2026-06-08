#include <stdio.h>
#include <stdlib.h>

#define MAX_PROCESS 100

typedef struct {
    int pid;                // 进程ID
    double arrival;         // 到达时间
    double burst;           // 服务时间（运行时间）
    double start;           // 开始运行时间
    double finish;          // 完成时间
    double turnaround;      // 周转时间
    double weighted_turn;   // 带权周转时间
} Process;

// 比较函数：按到达时间升序，到达相同则按 pid 升序
int cmp_arrival(const void *a, const void *b) {
    Process *p1 = (Process *)a;
    Process *p2 = (Process *)b;
    if (p1->arrival != p2->arrival)
        return (p1->arrival > p2->arrival) ? 1 : -1;
    else
        return (p1->pid - p2->pid);
}

int main() {
    Process proc[MAX_PROCESS];
    int n, i;

    printf("========== FCFS 调度模拟 ==========\n");
    printf("请输入进程数量: ");
    scanf("%d", &n);

    // 动态输入进程参数
    for (i = 0; i < n; i++) {
        proc[i].pid = i + 1;
        printf("进程 P%d 到达时间: ", i+1);
        scanf("%lf", &proc[i].arrival);
        printf("进程 P%d 服务时间: ", i+1);
        scanf("%lf", &proc[i].burst);
    }

    // 按到达时间排序
    qsort(proc, n, sizeof(Process), cmp_arrival);

    // 模拟 FCFS 调度
    double current_time = 0;
    double total_turn = 0, total_weighted_turn = 0;

    printf("\n调度顺序及时间表：\n");
    printf("---------------------------------------------------------------\n");
    printf("进程\t到达时间\t服务时间\t开始时间\t完成时间\t周转时间\t带权周转时间\n");

    for (i = 0; i < n; i++) {
        // 当前进程的开始时间 = max(当前时间, 进程到达时间)
        if (current_time < proc[i].arrival)
            current_time = proc[i].arrival;
        proc[i].start = current_time;

        // 完成时间
        proc[i].finish = proc[i].start + proc[i].burst;

        // 周转时间 = 完成 - 到达
        proc[i].turnaround = proc[i].finish - proc[i].arrival;

        // 带权周转时间 = 周转 / 服务
        proc[i].weighted_turn = proc[i].turnaround / proc[i].burst;

        // 累加用于平均
        total_turn += proc[i].turnaround;
        total_weighted_turn += proc[i].weighted_turn;

        // 输出当前进程信息
        printf("P%d\t%.2f\t\t%.2f\t\t%.2f\t\t%.2f\t\t%.2f\t\t%.2f\n",
               proc[i].pid, proc[i].arrival, proc[i].burst,
               proc[i].start, proc[i].finish,
               proc[i].turnaround, proc[i].weighted_turn);

        // 更新当前时间为进程完成时间
        current_time = proc[i].finish;
    }

    // 输出平均指标
    printf("---------------------------------------------------------------\n");
    printf("平均周转时间: %.3f\n", total_turn / n);
    printf("平均带权周转时间: %.3f\n", total_weighted_turn / n);

    return 0;
}
