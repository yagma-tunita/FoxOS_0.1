#ifndef __FOXOS_SHELL_H
#define __FOXOS_SHELL_H

#include "../drivers/vga.h"
#include "../drivers/keyboard.h"
#include "../file/fs.h"
#include "../common/log.h"
#include "../libc/string.h"
#include "../libc/malloc.h"
#include "../libc/stdio.h"

#define SHELL_MAX_LINE 256
#define SHELL_HISTORY_SIZE 16

static char history[SHELL_HISTORY_SIZE][SHELL_MAX_LINE];
static int history_count = 0;
static int history_pos = -1;
static char current_dir[256] = "/";
static char prompt[32];

static inline void shell_update_prompt(void) {
    u8 old_color = vga_get_color();
    vga_set_color(COLOR_LIGHT_GREEN, COLOR_BLACK);
    snprintf(prompt, sizeof(prompt), "[%s]$ ", current_dir);
    vga_set_color(VGA_FG(old_color), VGA_BG(old_color));
}

static inline void shell_print_prompt(void) {
    u8 old_color = vga_get_color();
    vga_set_color(COLOR_LIGHT_GREEN, COLOR_BLACK);
    printf("%s", prompt);
    vga_set_color(VGA_FG(old_color), VGA_BG(old_color));
}

static inline char* shell_trim(char* str) {
    while (*str == ' ') str++;
    if (*str == '\0') return str;
    char* end = str + strlen(str) - 1;
    while (end > str && *end == ' ') end--;
    *(end + 1) = '\0';
    return str;
}

static inline char** shell_split_args(char* cmd, int* argc) {
    *argc = 0;
    char** args = (char**)malloc(sizeof(char*) * (SHELL_MAX_LINE / 2));
    if (!args) return NULL;
    char* token = strtok(cmd, " ");
    while (token) {
        args[(*argc)++] = token;
        token = strtok(NULL, " ");
    }
    return args;
}

static inline char* shell_resolve_path(const char* input) {
    if (!input || *input == '\0') return NULL;
    if (input[0] == '/') {
        char* result = (char*)malloc(strlen(input) + 1);
        if (result) strcpy(result, input);
        return result;
    } else {
        size_t cur_len = strlen(current_dir);
        size_t in_len = strlen(input);
        char* result = (char*)malloc(cur_len + in_len + 2);
        if (!result) return NULL;
        strcpy(result, current_dir);
        if (result[cur_len - 1] != '/') strcat(result, "/");
        strcat(result, input);
        return result;
    }
}

static inline int shell_cd(const char* path) {
    char* resolved = shell_resolve_path(path);
    if (!resolved) return -1;
    int is_dir = fs_is_dir(resolved);
    if (is_dir) {
        strcpy(current_dir, resolved);
        shell_update_prompt();
        free(resolved);
        return 0;
    }
    free(resolved);
    return -1;
}

static inline int shell_ls(const char* path) {
    char* target = path ? shell_resolve_path(path) : shell_resolve_path(current_dir);
    if (!target) return -1;
    char** entries = NULL;
    size_t count = 0;
    int ret = fs_list_dir(target, &entries, &count);
    if (ret == 0 && entries) {
        for (size_t i = 0; i < count; i++) {
            printf("%s\n", entries[i]);
            free(entries[i]);
        }
        free(entries);
    } else {
        printf("ls: cannot access '%s'\n", target);
        ret = -1;
    }
    free(target);
    return ret;
}

static inline int shell_cat(const char* path) {
    char* resolved = shell_resolve_path(path);
    if (!resolved) return -1;
    if (fs_exists(resolved) && fs_is_file(resolved)) {
        char* buf = (char*)malloc(512);
        if (!buf) {
            free(resolved);
            return -1;
        }
        ssize_t n;
        size_t offset = 0;
        do {
            n = fs_read(resolved, buf, 511, offset);
            if (n > 0) {
                buf[n] = '\0';
                printf("%s", buf);
                offset += n;
            }
        } while (n == 511);
        free(buf);
        printf("\n");
        free(resolved);
        return 0;
    } else {
        printf("cat: %s: No such file\n", resolved);
        free(resolved);
        return -1;
    }
}

static inline int shell_echo(int argc, char** argv) {
    for (int i = 1; i < argc; i++) {
        printf("%s", argv[i]);
        if (i < argc - 1) printf(" ");
    }
    printf("\n");
    return 0;
}

static inline int shell_clear(void) {
    vga_clear();
    return 0;
}

static inline void shell_help(void) {
    printf("Available commands:\n");
    printf("  ls [path]        - list directory contents\n");
    printf("  cd <dir>         - change current directory\n");
    printf("  cat <file>       - display file contents\n");
    printf("  echo <text>      - display text\n");
    printf("  clear            - clear screen\n");
    printf("  history          - show command history\n");
    printf("  help             - show this help\n");
    printf("  exit             - exit shell\n");
}

static inline void shell_add_history(const char* line) {
    if (history_count < SHELL_HISTORY_SIZE) {
        strcpy(history[history_count], line);
        history_count++;
    } else {
        for (int i = 1; i < SHELL_HISTORY_SIZE; i++)
            strcpy(history[i - 1], history[i]);
        strcpy(history[SHELL_HISTORY_SIZE - 1], line);
    }
    history_pos = history_count;
}

static inline char* shell_get_history(int offset) {
    int new_pos = history_pos + offset;
    if (new_pos < 0) return NULL;
    if (new_pos > history_count - 1) return NULL;
    history_pos = new_pos;
    return history[history_pos];
}

// 简化版 shell 主循环：只处理普通字符、回车、退格，无高亮，无上下箭头
static inline void shell_run(void) {
    vga_clear();
    printf("FoxOS Shell\n");
    printf("Type 'help' for commands\n");
    shell_update_prompt();

    char line[SHELL_MAX_LINE];
    int idx = 0;

    shell_print_prompt();
    while (1) {
        char c = keyboard_read_char();
        if (c == '\n') {
            line[idx] = '\0';
            printf("\n");
            if (strlen(line) > 0) {
                shell_add_history(line);
                char* cmd_copy = (char*)malloc(strlen(line) + 1);
                if (cmd_copy) {
                    strcpy(cmd_copy, line);
                    char* cmd_trim = shell_trim(cmd_copy);
                    int argc = 0;
                    char** argv = shell_split_args(cmd_trim, &argc);
                    if (argc > 0) {
                        if (strcmp(argv[0], "exit") == 0) {
                            free(argv);
                            free(cmd_copy);
                            printf("Goodbye!\n");
                            break;
                        } else if (strcmp(argv[0], "help") == 0) {
                            shell_help();
                        } else if (strcmp(argv[0], "clear") == 0) {
                            shell_clear();
                        } else if (strcmp(argv[0], "ls") == 0) {
                            if (argc >= 2) shell_ls(argv[1]);
                            else shell_ls(NULL);
                        } else if (strcmp(argv[0], "cd") == 0) {
                            if (argc >= 2) shell_cd(argv[1]);
                            else shell_cd("/");
                        } else if (strcmp(argv[0], "cat") == 0) {
                            if (argc >= 2) shell_cat(argv[1]);
                            else printf("cat: missing operand\n");
                        } else if (strcmp(argv[0], "echo") == 0) {
                            shell_echo(argc, argv);
                        } else if (strcmp(argv[0], "history") == 0) {
                            for (int i = 0; i < history_count; i++)
                                printf("%d  %s\n", i + 1, history[i]);
                        } else {
                            printf("%s: command not found\n", argv[0]);
                        }
                    }
                    free(argv);
                    free(cmd_copy);
                }
            }
            // 重置
            idx = 0;
            line[0] = '\0';
            shell_print_prompt();
        } else if (c == '\b') {
            if (idx > 0) {
                idx--;
                line[idx] = '\0';
                printf("\b \b");
            }
        } else if (idx < SHELL_MAX_LINE - 1) {
            line[idx++] = c;
            line[idx] = '\0';
            printf("%c", c);
        }
    }
}

#endif