#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_FILES 64
#define MAX_FILENAME 20
#define MAX_FILE_SIZE 1024

typedef struct {
    char name[MAX_FILENAME];
    char data[MAX_FILE_SIZE];
    int size;
    time_t created_time;
    time_t modified_time;
} FileEntry;

static FileEntry files[MAX_FILES];

// 查找文件，返回索引，未找到返回 -1
int find_file(const char *name) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].name[0] != '\0' && strcmp(files[i].name, name) == 0)
            return i;
    }
    return -1;
}

// 创建文件
void create_file(const char *name) {
    if (strlen(name) >= MAX_FILENAME) {
        printf("文件名过长（最大 %d 字符）\n", MAX_FILENAME - 1);
        return;
    }
    if (find_file(name) != -1) {
        printf("文件已存在\n");
        return;
    }
    int idx = -1;
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].name[0] == '\0') {
            idx = i;
            break;
        }
    }
    if (idx == -1) {
        printf("文件数量已达上限（%d）\n", MAX_FILES);
        return;
    }
    strcpy(files[idx].name, name);
    files[idx].size = 0;
    files[idx].data[0] = '\0';
    files[idx].created_time = time(NULL);
    files[idx].modified_time = files[idx].created_time;
    printf("文件 '%s' 创建成功\n", name);
}

// 写入文件（覆盖模式）
void write_file(const char *name, const char *content) {
    int idx = find_file(name);
    if (idx == -1) {
        printf("文件 '%s' 不存在\n", name);
        return;
    }
    int len = strlen(content);
    if (len >= MAX_FILE_SIZE) {
        printf("内容过长（最大 %d 字节）\n", MAX_FILE_SIZE - 1);
        return;
    }
    strcpy(files[idx].data, content);
    files[idx].size = len;
    files[idx].modified_time = time(NULL);
    printf("写入成功，大小 %d 字节\n", len);
}

// 读取文件
void read_file(const char *name) {
    int idx = find_file(name);
    if (idx == -1) {
        printf("文件 '%s' 不存在\n", name);
        return;
    }
    if (files[idx].size == 0) {
        printf("文件为空\n");
        return;
    }
    printf("文件内容:\n%s\n", files[idx].data);
}

// 删除文件
void delete_file(const char *name) {
    int idx = find_file(name);
    if (idx == -1) {
        printf("文件 '%s' 不存在\n", name);
        return;
    }
    memset(&files[idx], 0, sizeof(FileEntry));
    printf("文件 '%s' 已删除\n", name);
}

// 列出所有文件
void list_files() {
    printf("\n文件列表:\n");
    int count = 0;
    for (int i = 0; i < MAX_FILES; i++) {
        if (files[i].name[0] != '\0') {
            printf("  %s\t\t大小: %d 字节\n", files[i].name, files[i].size);
            count++;
        }
    }
    if (count == 0) printf("  (无文件)\n");
    printf("总文件数: %d\n", count);
}

// 显示帮助
void show_help() {
    printf("\n可用命令:\n");
    printf("  create <文件名>          - 创建文件\n");
    printf("  write <文件名> <内容>    - 写入内容（覆盖）\n");
    printf("  read <文件名>            - 读取文件内容\n");
    printf("  delete <文件名>          - 删除文件\n");
    printf("  list                     - 列出所有文件\n");
    printf("  help                     - 显示帮助\n");
    printf("  exit                     - 退出程序\n");
}

int main() {
    char line[256];
    printf("\n========== 内存版单级目录文件系统 ==========\n");
    printf("所有数据存储在内存中，程序退出后数据会丢失。\n");
    show_help();

    while (1) {
        printf("\n>> ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) break;
        line[strcspn(line, "\n")] = '\0';  // 去掉换行符
        if (strlen(line) == 0) continue;

        char cmd[32], arg1[64], arg2[256];
        int n = sscanf(line, "%31s %63s %255s", cmd, arg1, arg2);

        if (strcmp(cmd, "create") == 0 && n >= 2) {
            create_file(arg1);
        } else if (strcmp(cmd, "write") == 0 && n >= 3) {
            write_file(arg1, arg2);
        } else if (strcmp(cmd, "read") == 0 && n >= 2) {
            read_file(arg1);
        } else if (strcmp(cmd, "delete") == 0 && n >= 2) {
            delete_file(arg1);
        } else if (strcmp(cmd, "list") == 0) {
            list_files();
        } else if (strcmp(cmd, "help") == 0) {
            show_help();
        } else if (strcmp(cmd, "exit") == 0) {
            printf("退出文件系统。\n");
            break;
        } else {
            printf("未知命令，输入 help 查看帮助\n");
        }
    }
    return 0;
}
