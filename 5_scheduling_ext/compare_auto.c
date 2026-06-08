#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

#define MAX_PROCESS 100
#define EPS 1e-9
#define TOL 1e-6          // 宽松容差，用于避免浮点累积误差卡死

typedef struct {
    int pid;
    double arrival;
    double burst;
    double remaining;
    double start;
    double finish;
    double turnaround;
    double weighted_turn;
    int finished;
} Process;

// 辅助函数
void copy_process(Process *dest, Process *src, int n) {
    for (int i = 0; i < n; i++) dest[i] = src[i];
}

int cmp_arrival(const void *a, const void *b) {
    Process *p1 = (Process *)a;
    Process *p2 = (Process *)b;
    if (fabs(p1->arrival - p2->arrival) > TOL)
        return (p1->arrival > p2->arrival) ? 1 : -1;
    return p1->pid - p2->pid;
}

// 安全舍入函数，消除浮点累积误差
double safe_round(double x) {
    return round(x * 1e6) / 1e6;
}

// ================== FCFS ==================
void fcfs(Process proc[], int n) {
    qsort(proc, n, sizeof(Process), cmp_arrival);
    double cur = 0;
    for (int i = 0; i < n; i++) {
        if (cur < proc[i].arrival - TOL) cur = proc[i].arrival;
        proc[i].start = cur;
        proc[i].finish = cur + proc[i].burst;
        proc[i].turnaround = proc[i].finish - proc[i].arrival;
        proc[i].weighted_turn = proc[i].turnaround / proc[i].burst;
        cur = proc[i].finish;
        cur = safe_round(cur);
    }
}

// ================== SJF (非抢占) ==================
void sjf(Process proc[], int n) {
    int finished = 0;
    double cur = 0;
    int done[MAX_PROCESS] = {0};
    while (finished < n) {
        int sel = -1;
        double min_burst = 1e18;
        for (int i = 0; i < n; i++) {
            if (!done[i] && proc[i].arrival <= cur + TOL && proc[i].burst < min_burst) {
                min_burst = proc[i].burst;
                sel = i;
            }
        }
        if (sel == -1) {
            double next = 1e18;
            for (int i = 0; i < n; i++)
                if (!done[i] && proc[i].arrival < next) next = proc[i].arrival;
            cur = next;
            cur = safe_round(cur);
            continue;
        }
        proc[sel].start = cur;
        proc[sel].finish = cur + proc[sel].burst;
        proc[sel].turnaround = proc[sel].finish - proc[sel].arrival;
        proc[sel].weighted_turn = proc[sel].turnaround / proc[sel].burst;
        cur = proc[sel].finish;
        cur = safe_round(cur);
        done[sel] = 1;
        finished++;
    }
}

// ================== 标准 RR (固定时间片=2) ==================
void rr_standard(Process proc[], int n, double quantum) {
    double remain[MAX_PROCESS];
    for (int i = 0; i < n; i++) remain[i] = proc[i].burst;
    int finished = 0;
    double cur = 0;
    int queue[MAX_PROCESS], front = 0, rear = 0;
    int inq[MAX_PROCESS] = {0};
    for (int i = 0; i < n; i++)
        if (proc[i].arrival <= cur + TOL) {
            queue[rear++] = i; inq[i] = 1;
        }
    while (finished < n) {
        if (front == rear) {
            double next = 1e18;
            for (int i = 0; i < n; i++)
                if (remain[i] > TOL && proc[i].arrival < next) next = proc[i].arrival;
            cur = next;
            cur = safe_round(cur);
            for (int i = 0; i < n; i++)
                if (remain[i] > TOL && proc[i].arrival <= cur + TOL && !inq[i]) {
                    queue[rear++] = i; inq[i] = 1;
                }
            continue;
        }
        int idx = queue[front++];
        inq[idx] = 0;
        if (remain[idx] < TOL) continue;
        if (fabs(remain[idx] - proc[idx].burst) < TOL) proc[idx].start = cur;
        double exec = (remain[idx] < quantum) ? remain[idx] : quantum;
        cur += exec;
        cur = safe_round(cur);
        remain[idx] -= exec;
        remain[idx] = safe_round(remain[idx]);
        for (int i = 0; i < n; i++)
            if (remain[i] > TOL && proc[i].arrival <= cur + TOL && !inq[i] && i != idx) {
                queue[rear++] = i; inq[i] = 1;
            }
        if (remain[idx] > TOL) {
            queue[rear++] = idx; inq[idx] = 1;
        } else {
            proc[idx].finish = cur;
            proc[idx].turnaround = cur - proc[idx].arrival;
            proc[idx].weighted_turn = proc[idx].turnaround / proc[idx].burst;
            finished++;
        }
    }
}

// ---------- 循环队列（容量 n+1，彻底防溢出） ----------
typedef struct {
    int *data;
    int capacity;
    int front, rear, size;
} Queue;

Queue* create_queue(int cap) {
    Queue *q = (Queue*)malloc(sizeof(Queue));
    q->capacity = cap;
    q->data = (int*)malloc(sizeof(int) * cap);
    q->front = 0;
    q->rear = -1;
    q->size = 0;
    return q;
}

int is_empty(Queue *q) { return q->size == 0; }

void enqueue(Queue *q, int val) {
    if (q->size == q->capacity) {
        printf("错误：就绪队列溢出！\n");
        exit(1);
    }
    q->rear = (q->rear + 1) % q->capacity;
    q->data[q->rear] = val;
    q->size++;
}

int dequeue(Queue *q) {
    int val = q->data[q->front];
    q->front = (q->front + 1) % q->capacity;
    q->size--;
    return val;
}

void destroy_queue(Queue *q) {
    free(q->data);
    free(q);
}

// ================== 改进版 RR（健壮轮转 + 最优时间片搜索） ==================
void rr_improved_with_quantum(Process proc[], int n, double quantum) {
    qsort(proc, n, sizeof(Process), cmp_arrival);
    for (int i = 0; i < n; i++) {
        proc[i].remaining = proc[i].burst;
        proc[i].finished = 0;
    }
    int finished = 0;
    double cur = 0;
    Queue *ready = create_queue(n + 1);
    int *in_queue = (int*)calloc(n, sizeof(int));

    for (int i = 0; i < n; i++) {
        if (proc[i].arrival <= cur + TOL) {
            enqueue(ready, i);
            in_queue[i] = 1;
        }
    }

    while (finished < n) {
        if (is_empty(ready)) {
            double next = 1e18;
            for (int i = 0; i < n; i++)
                if (proc[i].remaining > TOL && proc[i].arrival < next)
                    next = proc[i].arrival;
            cur = next;
            cur = safe_round(cur);
            for (int i = 0; i < n; i++)
                if (proc[i].remaining > TOL && proc[i].arrival <= cur + TOL && !in_queue[i]) {
                    enqueue(ready, i);
                    in_queue[i] = 1;
                }
            continue;
        }

        int idx = dequeue(ready);
        in_queue[idx] = 0;
        if (proc[idx].finished) continue;

        if (fabs(proc[idx].remaining - proc[idx].burst) < TOL)
            proc[idx].start = cur;

        double exec_time = (proc[idx].remaining < quantum) ? proc[idx].remaining : quantum;
        cur += exec_time;
        cur = safe_round(cur);
        proc[idx].remaining -= exec_time;
        proc[idx].remaining = safe_round(proc[idx].remaining);

        for (int i = 0; i < n; i++) {
            if (proc[i].remaining > TOL && !in_queue[i] && i != idx && proc[i].arrival <= cur + TOL) {
                enqueue(ready, i);
                in_queue[i] = 1;
            }
        }

        if (proc[idx].remaining <= TOL) {
            proc[idx].finish = cur;
            proc[idx].turnaround = cur - proc[idx].arrival;
            proc[idx].weighted_turn = proc[idx].turnaround / proc[idx].burst;
            proc[idx].finished = 1;
            finished++;
        } else {
            enqueue(ready, idx);
            in_queue[idx] = 1;
        }
    }

    free(in_queue);
    destroy_queue(ready);
}

// 自动尝试多个时间片，返回最优平均周转时间
double rr_improved_best(Process proc[], int n, double *best_quantum, double *best_weighted) {
    double min_avg_turn = 1e18;
    double best_q = 2.0, best_w = 0;
    Process temp[MAX_PROCESS];
    // 尝试时间片 1.0, 1.5, 2.0, ..., 5.0
    for (double q = 1.0; q <= 5.0; q += 0.5) {
        copy_process(temp, proc, n);
        rr_improved_with_quantum(temp, n, q);
        double sum_turn = 0, sum_w = 0;
        for (int i = 0; i < n; i++) {
            sum_turn += temp[i].turnaround;
            sum_w += temp[i].weighted_turn;
        }
        double avg_t = sum_turn / n;
        if (avg_t < min_avg_turn) {
            min_avg_turn = avg_t;
            best_q = q;
            best_w = sum_w / n;
        }
    }
    *best_quantum = best_q;
    *best_weighted = best_w;
    return min_avg_turn;
}

// ================== 主程序 ==================
int main(int argc, char *argv[]) {
    int n;
    if (argc == 2) {
        n = atoi(argv[1]);
        if (n < 1 || n > MAX_PROCESS) n = 5;
    } else {
        n = 5;
    }
    srand(time(NULL));
    Process original[MAX_PROCESS];
    printf("========== 自动随机测试（进程数=%d） ==========\n", n);
    for (int i = 0; i < n; i++) {
        original[i].pid = i + 1;
        original[i].arrival = rand() % 10;
        original[i].burst = (rand() % 8) + 1;
        printf("P%d: arrival=%.0f, burst=%.0f\n", i+1, original[i].arrival, original[i].burst);
    }

    double avg_turn[4], avg_weighted[4];
    char *algo_name[] = {"FCFS", "SJF", "RR_standard(2)", "RR_improved(best)"};
    Process proc[MAX_PROCESS];
    double sum_turn, sum_w;

    // FCFS
    copy_process(proc, original, n);
    fcfs(proc, n);
    sum_turn = sum_w = 0;
    for (int i = 0; i < n; i++) {
        sum_turn += proc[i].turnaround;
        sum_w += proc[i].weighted_turn;
    }
    avg_turn[0] = sum_turn / n;
    avg_weighted[0] = sum_w / n;

    // SJF
    copy_process(proc, original, n);
    sjf(proc, n);
    sum_turn = sum_w = 0;
    for (int i = 0; i < n; i++) {
        sum_turn += proc[i].turnaround;
        sum_w += proc[i].weighted_turn;
    }
    avg_turn[1] = sum_turn / n;
    avg_weighted[1] = sum_w / n;

    // 标准 RR (时间片=2)
    copy_process(proc, original, n);
    rr_standard(proc, n, 2.0);
    sum_turn = sum_w = 0;
    for (int i = 0; i < n; i++) {
        sum_turn += proc[i].turnaround;
        sum_w += proc[i].weighted_turn;
    }
    avg_turn[2] = sum_turn / n;
    avg_weighted[2] = sum_w / n;

    // 改进 RR（自动选择最优时间片）
    copy_process(proc, original, n);
    double best_q, best_w;
    avg_turn[3] = rr_improved_best(proc, n, &best_q, &best_w);
    avg_weighted[3] = best_w;

    printf("\n========== 性能对比结果 ==========\n");
    printf("%-25s %12s %12s\n", "算法", "平均周转时间", "平均带权周转时间");
    for (int i = 0; i < 4; i++) {
        printf("%-25s %12.3f %12.3f\n", algo_name[i], avg_turn[i], avg_weighted[i]);
    }
    printf("（改进版 RR 自动选用时间片 = %.1f）\n", best_q);
    printf("\nCSV格式:\n算法,平均周转时间,平均带权周转时间\n");
    for (int i = 0; i < 4; i++) {
        printf("%s,%.3f,%.3f\n", algo_name[i], avg_turn[i], avg_weighted[i]);
    }
    return 0;
}
