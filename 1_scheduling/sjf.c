#include <stdio.h>
#include <stdlib.h>

#define MAX_PROCESS 100

typedef struct {
    int pid;                // 进程ID
    double arrival;         // 到达时间
    double burst;           // 服务时间
    double start;           // 开始时间
    double finish;          // 完成时间
    double turnaround;      // 周转时间
    double weighted_turn;   // 带权周转时间
    int is_finished;        // 是否已完成调度（0未完成，1完成）
} Process;

int main() {
    Process proc[MAX_PROCESS];
    int n, i, j;
    int finished_count = 0;
    double current_time = 0;
    double total_turn = 0, total_weighted_turn = 0;

    printf("========== SJF (非抢占式) 调度模拟 ==========\n");
    printf("请输入进程数量: ");
    scanf("%d", &n);

    // 输入进程参数
    for (i = 0; i < n; i++) {
        proc[i].pid = i + 1;
        printf("进程 P%d 到达时间: ", i + 1);
        scanf("%lf", &proc[i].arrival);
        printf("进程 P%d 服务时间: ", i + 1);
        scanf("%lf", &proc[i].burst);
        proc[i].is_finished = 0;
    }

    printf("\n调度顺序及时间表：\n");
    printf("--------------------------------------------------------------------------------\n");
    printf("进程\t到达时间\t服务时间\t开始时间\t完成时间\t周转时间\t带权周转时间\n");

    // SJF 调度（非抢占式）
    while (finished_count < n) {
        int selected = -1;
        double min_burst = 999999;

        // 找到当前时间已经到达且未完成的进程中，服务时间最短的进程
        for (i = 0; i < n; i++) {
            if (!proc[i].is_finished && proc[i].arrival <= current_time) {
                if (proc[i].burst < min_burst) {
                    min_burst = proc[i].burst;
                    selected = i;
                } else if (proc[i].burst == min_burst && proc[i].arrival < proc[selected].arrival) {
                    // 服务时间相同时，选到达时间早的
                    selected = i;
                }
            }
        }

        // 如果没有进程到达，则将当前时间推进到下一个进程的到达时间
        if (selected == -1) {
            double next_arrival = 999999;
            for (i = 0; i < n; i++) {
                if (!proc[i].is_finished && proc[i].arrival < next_arrival) {
                    next_arrival = proc[i].arrival;
                }
            }
            current_time = next_arrival;
            continue;
        }

        // 开始运行选中的进程（非抢占式，一气呵成）
        proc[selected].start = current_time;
        proc[selected].finish = proc[selected].start + proc[selected].burst;
        proc[selected].turnaround = proc[selected].finish - proc[selected].arrival;
        proc[selected].weighted_turn = proc[selected].turnaround / proc[selected].burst;

        // 累加统计
        total_turn += proc[selected].turnaround;
        total_weighted_turn += proc[selected].weighted_turn;

        // 输出进程信息
        printf("P%d\t%.2f\t\t%.2f\t\t%.2f\t\t%.2f\t\t%.2f\t\t%.2f\n",
               proc[selected].pid, proc[selected].arrival, proc[selected].burst,
               proc[selected].start, proc[selected].finish,
               proc[selected].turnaround, proc[selected].weighted_turn);

        // 标记完成
        proc[selected].is_finished = 1;
        finished_count++;
        // 更新当前时间为此进程的完成时间
        current_time = proc[selected].finish;
    }

    printf("--------------------------------------------------------------------------------\n");
    printf("平均周转时间: %.3f\n", total_turn / n);
    printf("平均带权周转时间: %.3f\n", total_weighted_turn / n);

    return 0;
}
