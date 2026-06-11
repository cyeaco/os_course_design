// filesystem.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_NAME 32
#define MAX_CHILDREN 16

typedef struct FSNode {
    char name[MAX_NAME];
    int is_dir;          // 1:目录, 0:文件
    int size;            // 文件大小
    struct FSNode *parent;
    struct FSNode *children[MAX_CHILDREN];
    int child_count;
} FSNode;

FSNode *root = NULL;
FSNode *cwd = NULL;   // 当前工作目录

FSNode* create_node(const char* name, int is_dir) {
    FSNode *node = (FSNode*)malloc(sizeof(FSNode));
    strcpy(node->name, name);
    node->is_dir = is_dir;
    node->size = is_dir ? 0 : rand() % 1000;
    node->parent = NULL;
    node->child_count = 0;
    return node;
}

void init_fs() {
    root = create_node("/", 1);
    cwd = root;
}

void list_dir(FSNode *dir) {
    if (!dir->is_dir) {
        printf("不是一个目录\n");
        return;
    }
    printf("%-20s %-6s %-10s\n", "名称", "类型", "大小");
    for (int i = 0; i < dir->child_count; i++) {
        FSNode *c = dir->children[i];
        printf("%-20s %-6s %-10d\n", c->name, c->is_dir ? "DIR" : "FILE", c->size);
    }
}

FSNode* find_child(FSNode *dir, const char* name) {
    for (int i = 0; i < dir->child_count; i++)
        if (strcmp(dir->children[i]->name, name) == 0)
            return dir->children[i];
    return NULL;
}

void mkdir_fs(const char* name) {
    if (find_child(cwd, name)) {
        printf("目录或文件已存在\n");
        return;
    }
    if (cwd->child_count >= MAX_CHILDREN) {
        printf("目录已满\n");
        return;
    }
    FSNode *newdir = create_node(name, 1);
    newdir->parent = cwd;
    cwd->children[cwd->child_count++] = newdir;
    printf("创建目录 %s 成功\n", name);
}

void touch_fs(const char* name) {
    if (find_child(cwd, name)) {
        printf("文件已存在\n");
        return;
    }
    if (cwd->child_count >= MAX_CHILDREN) {
        printf("目录已满\n");
        return;
    }
    FSNode *file = create_node(name, 0);
    file->parent = cwd;
    cwd->children[cwd->child_count++] = file;
    printf("创建文件 %s 成功, 大小 %d\n", name, file->size);
}

void rm_fs(const char* name) {
    int idx = -1;
    for (int i = 0; i < cwd->child_count; i++) {
        if (strcmp(cwd->children[i]->name, name) == 0) {
            idx = i;
            break;
        }
    }
    if (idx == -1) {
        printf("没有找到 %s\n", name);
        return;
    }
    FSNode *target = cwd->children[idx];
    if (target->is_dir && target->child_count > 0) {
        printf("目录不为空，不能删除\n");
        return;
    }
    free(target);
    for (int i = idx; i < cwd->child_count - 1; i++)
        cwd->children[i] = cwd->children[i+1];
    cwd->child_count--;
    printf("删除 %s 成功\n", name);
}

void cd_fs(const char* path) {
    if (strcmp(path, "..") == 0) {
        if (cwd->parent) cwd = cwd->parent;
        return;
    }
    if (strcmp(path, "/") == 0) {
        cwd = root;
        return;
    }
    FSNode *dir = find_child(cwd, path);
    if (dir && dir->is_dir) {
        cwd = dir;
    } else {
        printf("目录不存在\n");
    }
}

void print_tree(FSNode *node, int depth) {
    for (int i = 0; i < depth; i++) printf("  ");
    printf("|-- %s (%s)\n", node->name, node->is_dir ? "DIR" : "FILE");
    for (int i = 0; i < node->child_count; i++)
        print_tree(node->children[i], depth + 1);
}

void filesystem_module() {
    init_fs();
    char cmd[20], arg[32];
    printf("极简文件系统，支持: ls, mkdir <name>, touch <name>, rm <name>, cd <dir>, tree, exit\n");
    while (1) {
        printf("%s> ", cwd->name);
        scanf("%s", cmd);
        if (strcmp(cmd, "ls") == 0) {
            list_dir(cwd);
        } else if (strcmp(cmd, "mkdir") == 0) {
            scanf("%s", arg);
            mkdir_fs(arg);
        } else if (strcmp(cmd, "touch") == 0) {
            scanf("%s", arg);
            touch_fs(arg);
        } else if (strcmp(cmd, "rm") == 0) {
            scanf("%s", arg);
            rm_fs(arg);
        } else if (strcmp(cmd, "cd") == 0) {
            scanf("%s", arg);
            cd_fs(arg);
        } else if (strcmp(cmd, "tree") == 0) {
            print_tree(root, 0);
        } else if (strcmp(cmd, "exit") == 0) {
            break;
        } else {
            printf("未知命令\n");
        }
    }
}