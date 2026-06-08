#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_NAME 32
#define MAX_CHILDREN 64
#define MAX_FILE_DATA 1024
#define MAX_PATH 256

typedef enum { TYPE_FILE, TYPE_DIR } NodeType;

typedef struct Node {
    char name[MAX_NAME];
    NodeType type;
    char data[MAX_FILE_DATA];
    int size;
    time_t ctime;
    time_t mtime;
    struct Node *parent;
    struct Node *children[MAX_CHILDREN];
    int child_count;
} Node;

static Node *root;
static Node *cwd;
static char cwd_path[MAX_PATH];

// 工具：释放整棵树
void free_tree(Node *node) {
    if (!node) return;
    for (int i = 0; i < node->child_count; i++)
        free_tree(node->children[i]);
    free(node);
}

// 初始化
void init_fs() {
    root = (Node*)calloc(1, sizeof(Node));
    strcpy(root->name, "/");
    root->type = TYPE_DIR;
    root->parent = NULL;
    root->child_count = 0;
    cwd = root;
    strcpy(cwd_path, "/");
}

// 在父目录中查找子节点
Node* find_child(Node *parent, const char *name) {
    for (int i = 0; i < parent->child_count; i++)
        if (strcmp(parent->children[i]->name, name) == 0)
            return parent->children[i];
    return NULL;
}

// 更新 cwd_path（简单重算）
void update_cwd_path() {
    if (cwd == root) {
        strcpy(cwd_path, "/");
        return;
    }
    char stack[MAX_PATH][MAX_NAME];
    int depth = 0;
    Node *tmp = cwd;
    while (tmp != root) {
        strcpy(stack[depth++], tmp->name);
        tmp = tmp->parent;
    }
    char buf[MAX_PATH] = "/";
    for (int i = depth-1; i >= 0; i--) {
        strcat(buf, stack[i]);
        if (i > 0) strcat(buf, "/");
    }
    strcpy(cwd_path, buf);
}

// ========== 路径解析（只用于查找已有节点） ==========
// 给定路径（绝对或相对），返回目标节点。失败返回NULL。
Node* get_node(const char *path) {
    if (!path || strlen(path) == 0) return NULL;
    // 复制路径
    char path_copy[MAX_PATH];
    strcpy(path_copy, path);
    // 确定起始节点
    Node *cur;
    char *start;
    if (path[0] == '/') {
        cur = root;
        start = path_copy + 1;
    } else {
        cur = cwd;
        start = path_copy;
    }
    // 空串表示根目录或当前目录
    if (strlen(start) == 0) return cur;
    // 分割
    char *token = strtok(start, "/");
    while (token != NULL) {
        Node *next = find_child(cur, token);
        if (next == NULL) return NULL;
        cur = next;
        token = strtok(NULL, "/");
    }
    return cur;
}

// ========== 获取父目录和最后分量名（用于创建） ==========
// 成功返回父节点，并将 last_component 填入；失败返回NULL。
Node* get_parent_and_last(const char *path, char *last_component) {
    if (!path || strlen(path) == 0) return NULL;
    char path_copy[MAX_PATH];
    strcpy(path_copy, path);
    // 去除结尾斜杠
    int len = strlen(path_copy);
    if (len > 1 && path_copy[len-1] == '/') path_copy[len-1] = '\0';
    // 分离目录和最后分量
    char *last_slash = strrchr(path_copy, '/');
    if (last_slash == NULL) {
        // 在当前目录下创建
        strcpy(last_component, path_copy);
        return cwd;
    }
    *last_slash = '\0';
    strcpy(last_component, last_slash + 1);
    // 获取父目录节点
    return get_node(path_copy);
}

// 切换目录
void change_dir(const char *path) {
    Node *target = get_node(path);
    if (target && target->type == TYPE_DIR) {
        cwd = target;
        update_cwd_path();
        printf("当前目录已切换至: %s\n", cwd_path);
    } else {
        printf("cd: 目录不存在\n");
    }
}

void pwd() {
    printf("%s\n", cwd_path);
}

void list_dir(const char *path) {
    Node *dir = (path && strlen(path) > 0) ? get_node(path) : cwd;
    if (!dir || dir->type != TYPE_DIR) {
        printf("ls: 目录不存在\n");
        return;
    }
    printf("\n目录 %s 内容:\n", (dir == cwd) ? cwd_path : path);
    if (dir->child_count == 0) {
        printf("  (空)\n");
    } else {
        for (int i = 0; i < dir->child_count; i++) {
            Node *child = dir->children[i];
            printf("%s\t%s\n", child->type == TYPE_DIR ? "DIR" : "FILE", child->name);
        }
    }
}

void mkdir(const char *path) {
    char last[MAX_NAME];
    Node *parent = get_parent_and_last(path, last);
    if (!parent || parent->type != TYPE_DIR) {
        printf("mkdir: 父目录不存在\n");
        return;
    }
    if (find_child(parent, last)) {
        printf("mkdir: 已存在同名条目\n");
        return;
    }
    if (parent->child_count >= MAX_CHILDREN) {
        printf("mkdir: 目录容量已达上限\n");
        return;
    }
    Node *new_dir = (Node*)calloc(1, sizeof(Node));
    strcpy(new_dir->name, last);
    new_dir->type = TYPE_DIR;
    new_dir->parent = parent;
    new_dir->child_count = 0;
    parent->children[parent->child_count++] = new_dir;
    printf("目录 '%s' 创建成功\n", last);
}

void create_file(const char *path) {
    char last[MAX_NAME];
    Node *parent = get_parent_and_last(path, last);
    if (!parent || parent->type != TYPE_DIR) {
        printf("create: 父目录不存在\n");
        return;
    }
    if (find_child(parent, last)) {
        printf("create: 文件已存在\n");
        return;
    }
    if (parent->child_count >= MAX_CHILDREN) {
        printf("create: 目录容量已达上限\n");
        return;
    }
    Node *file = (Node*)calloc(1, sizeof(Node));
    strcpy(file->name, last);
    file->type = TYPE_FILE;
    file->parent = parent;
    file->size = 0;
    file->data[0] = '\0';
    file->ctime = file->mtime = time(NULL);
    parent->children[parent->child_count++] = file;
    printf("文件 '%s' 创建成功\n", last);
}

void write_file(const char *path, const char *content) {
    Node *file = get_node(path);
    if (!file || file->type != TYPE_FILE) {
        printf("write: 文件不存在\n");
        return;
    }
    int len = strlen(content);
    if (len >= MAX_FILE_DATA) {
        printf("write: 内容过长（上限 %d 字节）\n", MAX_FILE_DATA-1);
        return;
    }
    strcpy(file->data, content);
    file->size = len;
    file->mtime = time(NULL);
    printf("写入成功，%d 字节\n", len);
}

void read_file(const char *path) {
    Node *file = get_node(path);
    if (!file || file->type != TYPE_FILE) {
        printf("read: 文件不存在\n");
        return;
    }
    if (file->size == 0) {
        printf("文件为空\n");
        return;
    }
    printf("文件内容:\n%s\n", file->data);
}

void delete_node(const char *path) {
    Node *target = get_node(path);
    if (!target) {
        printf("delete: 文件或目录不存在\n");
        return;
    }
    if (target == root) {
        printf("delete: 不能删除根目录\n");
        return;
    }
    // 检查是否为非空目录
    if (target->type == TYPE_DIR && target->child_count > 0) {
        printf("delete: 目录非空，无法删除\n");
        return;
    }
    Node *parent = target->parent;
    if (parent) {
        int idx = -1;
        for (int i = 0; i < parent->child_count; i++) {
            if (parent->children[i] == target) {
                idx = i;
                break;
            }
        }
        if (idx != -1) {
            for (int i = idx; i < parent->child_count-1; i++)
                parent->children[i] = parent->children[i+1];
            parent->child_count--;
        }
    }
    if (target->type == TYPE_DIR) free_tree(target);
    else free(target);
    printf("已删除: %s\n", path);
}

void show_help() {
    printf("\n可用命令:\n");
    printf("  mkdir <path>           - 创建目录\n");
    printf("  cd <path>              - 切换目录\n");
    printf("  pwd                    - 显示当前目录\n");
    printf("  ls [path]              - 列出目录内容\n");
    printf("  create <path>          - 创建空文件\n");
    printf("  write <path> <内容>    - 写入文件（覆盖）\n");
    printf("  read <path>            - 读取文件\n");
    printf("  delete <path>          - 删除文件或空目录\n");
    printf("  help                   - 显示帮助\n");
    printf("  exit                   - 退出程序\n");
}

int main() {
    init_fs();
    printf("\n========== 内存版多级目录文件系统（修复版） ==========\n");
    show_help();
    char line[512];
    while (1) {
        printf("\n[%s]$ ", cwd_path);
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) break;
        line[strcspn(line, "\n")] = 0;
        if (strlen(line) == 0) continue;
        char cmd[32], arg1[256], arg2[256];
        int n = sscanf(line, "%31s %255s %255s", cmd, arg1, arg2);
        if (strcmp(cmd, "mkdir") == 0 && n >= 2) mkdir(arg1);
        else if (strcmp(cmd, "cd") == 0 && n >= 2) change_dir(arg1);
        else if (strcmp(cmd, "pwd") == 0) pwd();
        else if (strcmp(cmd, "ls") == 0) {
            if (n >= 2) list_dir(arg1);
            else list_dir(NULL);
        }
        else if (strcmp(cmd, "create") == 0 && n >= 2) create_file(arg1);
        else if (strcmp(cmd, "write") == 0 && n >= 3) write_file(arg1, arg2);
        else if (strcmp(cmd, "read") == 0 && n >= 2) read_file(arg1);
        else if (strcmp(cmd, "delete") == 0 && n >= 2) delete_node(arg1);
        else if (strcmp(cmd, "help") == 0) show_help();
        else if (strcmp(cmd, "exit") == 0) break;
        else printf("未知命令，输入 help 查看帮助\n");
    }
    free_tree(root);
    return 0;
}
