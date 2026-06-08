#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PARTITIONS 100

// 分区结构体
typedef struct {
    int id;          // 进程ID（-1表示空闲）
    int size;        // 分区大小
    int start;       // 起始地址
} Partition;

Partition mem[MAX_PARTITIONS];
int partition_count; // 当前分区数量

// 初始化内存：一块空闲分区
void init_memory(int total_size) {
    partition_count = 1;
    mem[0].id = -1;
    mem[0].size = total_size;
    mem[0].start = 0;
}

// 显示当前内存分区情况
void show_memory() {
    printf("\n当前内存分区状态：\n");
    printf("------------------------------------------------\n");
    printf("起始地址\t大小\t\t状态\n");
    for (int i = 0; i < partition_count; i++) {
        printf("%d\t\t%d\t\t", mem[i].start, mem[i].size);
        if (mem[i].id == -1)
            printf("空闲\n");
        else
            printf("进程 P%d\n", mem[i].id);
    }
    printf("------------------------------------------------\n");
}

// 首次适应分配
int allocate(int pid, int size) {
    for (int i = 0; i < partition_count; i++) {
        if (mem[i].id == -1 && mem[i].size >= size) {
            // 正好相等，直接分配
            if (mem[i].size == size) {
                mem[i].id = pid;
                return 1;
            }
            // 分割分区：当前分区缩小，新增一块空闲分区（尾部）
            // 需要将后面的分区后移
            for (int j = partition_count; j > i + 1; j--) {
                mem[j] = mem[j-1];
            }
            // 修改原分区：占用size
            mem[i+1].id = -1;
            mem[i+1].size = mem[i].size - size;
            mem[i+1].start = mem[i].start + size;
            mem[i].id = pid;
            mem[i].size = size;
            partition_count++;
            return 1;
        }
    }
    return 0; // 分配失败
}

// 回收分区
int deallocate(int pid) {
    for (int i = 0; i < partition_count; i++) {
        if (mem[i].id == pid) {
            mem[i].id = -1; // 标记空闲
            // 尝试与前后空闲分区合并
            // 与前一个合并
            if (i > 0 && mem[i-1].id == -1) {
                mem[i-1].size += mem[i].size;
                // 删除当前分区
                for (int j = i; j < partition_count - 1; j++) {
                    mem[j] = mem[j+1];
                }
                partition_count--;
                i--; // 调整索引，继续检查后合并
            }
            // 与后一个合并
            if (i < partition_count - 1 && mem[i+1].id == -1) {
                mem[i].size += mem[i+1].size;
                for (int j = i+1; j < partition_count - 1; j++) {
                    mem[j] = mem[j+1];
                }
                partition_count--;
            }
            return 1;
        }
    }
    return 0; // 未找到进程
}

int main() {
    int total_mem, choice, pid, size;
    printf("========== 首次适应（First Fit）动态分区模拟 ==========\n");
    printf("请输入内存总大小: ");
    scanf("%d", &total_mem);
    init_memory(total_mem);
    show_memory();

    while (1) {
        printf("\n操作选项：\n");
        printf("1. 分配内存\n");
        printf("2. 回收内存\n");
        printf("3. 查看内存状态\n");
        printf("0. 退出\n");
        printf("请选择: ");
        scanf("%d", &choice);

        if (choice == 0) break;
        else if (choice == 1) {
            printf("请输入进程ID（整数）: ");
            scanf("%d", &pid);
            printf("请输入申请大小: ");
            scanf("%d", &size);
            if (allocate(pid, size)) {
                printf("分配成功！\n");
            } else {
                printf("分配失败，内存不足或无合适空闲块！\n");
            }
            show_memory();
        }
        else if (choice == 2) {
            printf("请输入要回收的进程ID: ");
            scanf("%d", &pid);
            if (deallocate(pid)) {
                printf("回收成功！\n");
            } else {
                printf("回收失败，未找到该进程！\n");
            }
            show_memory();
        }
        else if (choice == 3) {
            show_memory();
        }
        else {
            printf("无效选项！\n");
        }
    }

    printf("程序结束。\n");
    return 0;
}
