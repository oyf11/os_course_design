#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#define MAX_FRAMES 10
#define MAX_REF 100

int main() {
    int ref[MAX_REF];
    int frames[MAX_FRAMES];
    int n, nframes;
    int i, j, k;
    int page_faults = 0;
    int current = 0; // FIFO 队列指针（指向下一个被替换的位置）
    bool found;

    printf("========== FIFO 页面置换模拟 ==========\n");
    printf("请输入引用串长度: ");
    scanf("%d", &n);
    printf("请输入引用串（空格分隔）: ");
    for (i = 0; i < n; i++) {
        scanf("%d", &ref[i]);
    }
    printf("请输入物理块数: ");
    scanf("%d", &nframes);

    // 初始化内存块为 -1（表示空）
    for (i = 0; i < nframes; i++) {
        frames[i] = -1;
    }

    printf("\n页面置换过程：\n");
    printf("引用\t内存块状态\t\t缺页\n");
    for (i = 0; i < n; i++) {
        found = false;
        // 检查页面是否已在内存中
        for (j = 0; j < nframes; j++) {
            if (frames[j] == ref[i]) {
                found = true;
                break;
            }
        }

        if (!found) {
            // 缺页，进行置换
            frames[current] = ref[i];
            current = (current + 1) % nframes;
            page_faults++;

            // 输出内存块状态（带缺页标记）
            printf("%d\t", ref[i]);
            for (j = 0; j < nframes; j++) {
                if (frames[j] != -1)
                    printf("%d ", frames[j]);
                else
                    printf("- ");
            }
            printf("\t\t缺页\n");
        } else {
            // 命中，仅输出状态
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
