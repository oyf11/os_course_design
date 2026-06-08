#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#define MAX_FRAMES 10
#define MAX_REF 100

int main() {
    int ref[MAX_REF];
    int frames[MAX_FRAMES];
    int last_used[MAX_FRAMES]; // 记录每个内存块中页面的最近使用时间戳
    int n, nframes;
    int i, j, k;
    int page_faults = 0;
    int time = 0;
    bool found;

    printf("========== LRU 页面置换模拟 ==========\n");
    printf("请输入引用串长度: ");
    scanf("%d", &n);
    printf("请输入引用串（空格分隔）: ");
    for (i = 0; i < n; i++) {
        scanf("%d", &ref[i]);
    }
    printf("请输入物理块数: ");
    scanf("%d", &nframes);

    // 初始化内存块和最后使用时间
    for (i = 0; i < nframes; i++) {
        frames[i] = -1;
        last_used[i] = -1;
    }

    printf("\n页面置换过程：\n");
    printf("引用\t内存块状态\t\t缺页\n");

    for (i = 0; i < n; i++) {
        found = false;
        time++; // 每访问一次，时间增加

        // 检查页面是否已在内存中
        for (j = 0; j < nframes; j++) {
            if (frames[j] == ref[i]) {
                found = true;
                last_used[j] = time; // 更新使用时间
                break;
            }
        }

        if (!found) {
            // 缺页
            // 找一个空闲块，如果没有空闲块则找最久未使用的块
            int lru_index = 0;
            for (j = 1; j < nframes; j++) {
                if (last_used[j] < last_used[lru_index]) {
                    lru_index = j;
                }
            }
            // 如果该块空闲（-1），也将它视为最久未使用
            if (frames[lru_index] == -1) {
                // 空闲块直接占用
            }
            frames[lru_index] = ref[i];
            last_used[lru_index] = time;
            page_faults++;

            // 输出内存块状态
            printf("%d\t", ref[i]);
            for (j = 0; j < nframes; j++) {
                if (frames[j] != -1)
                    printf("%d ", frames[j]);
                else
                    printf("- ");
            }
            printf("\t\t缺页\n");
        } else {
            // 命中
            printf("%d\t", ref[i]);
            for (j = 0; j < nframes; j++) {
                if (frames[j] != -1)
                    printf("%d ", frames[j]);
                else
                    printf("- ");
            }
            printf("\n");
        }
    }

    printf("\n缺页次数: %d\n", page_faults);
    printf("缺页率: %.2f%%\n", (float)page_faults / n * 100);
    return 0;
}
