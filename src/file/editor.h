#ifndef __FOXOS_FILE_EDITOR_H
#define __FOXOS_FILE_EDITOR_H

#include "fs.h"
#include "../drivers/vga.h"
#include "../drivers/keyboard.h"
#include "../libc/string.h"
#include "../libc/malloc.h"

// ============================================================================
// Editor core (FoxTXT)
// ============================================================================

typedef enum {
    MODE_NORMAL,
    MODE_INSERT
} editor_mode_t;

static struct {
    char* filepath;                 // current file path (NULL if unnamed)
    char* content;                  // file content (null‑terminated)
    size_t size;                    // size in bytes (excluding null)
    size_t capacity;                // allocated capacity
    size_t cursor_idx;              // index in content
    int cursor_row;                 // screen row (0‑based, within visible window)
    int cursor_col;                 // screen column (0‑based)
    int top_row;                    // first visible line number
    int window_rows;                // number of rows available for text (VGA_HEIGHT - 1)
    editor_mode_t mode;             // current mode
    int dirty;                      // unsaved changes flag
} editor;

// Global exit flag for editor loop
static int editor_exit_requested = 0;

// ----- helper functions (line / index conversion) -----
static inline int editor_get_line_number(size_t idx) {
    int line = 1;
    for (size_t i = 0; i < idx && i < editor.size; i++)
        if (editor.content[i] == '\n') line++;
    return line;
}

static inline int editor_get_column_number(size_t idx) {
    int col = 0;
    while (idx > 0 && editor.content[idx - 1] != '\n') {
        col++;
        idx--;
    }
    return col;
}

static inline size_t editor_get_line_start(size_t idx) {
    if (idx == 0) return 0;
    while (idx > 0 && editor.content[idx - 1] != '\n') idx--;
    return idx;
}

static inline size_t editor_get_line_end(size_t idx) {
    while (idx < editor.size && editor.content[idx] != '\n') idx++;
    return idx;
}

// ----- rendering and cursor -----
static inline void editor_render(void) {
    u8 color = vga_get_color();

    // clear text area
    for (int y = 0; y < editor.window_rows; y++)
        for (int x = 0; x < VGA_WIDTH; x++)
            vga_putchar_at(' ', color, x, y);

    // find starting position in file according to top_row
    int line = 0;
    size_t pos = 0;
    for (size_t i = 0; i <= editor.size && line < editor.top_row; i++) {
        if (i == editor.size || editor.content[i] == '\n') {
            line++;
            pos = i + 1;
        }
    }

    // draw visible content
    int y = 0, x = 0;
    while (y < editor.window_rows && pos < editor.size) {
        char c = editor.content[pos];
        if (c == '\n') {
            y++;
            x = 0;
            pos++;
            continue;
        }
        if (c == '\t') {
            int spaces = 4 - (x % 4);
            for (int i = 0; i < spaces && x < VGA_WIDTH && y < editor.window_rows; i++) {
                vga_putchar_at(' ', color, x, y);
                x++;
            }
            if (x >= VGA_WIDTH) { x = 0; y++; }
        } else {
            vga_putchar_at(c, color, x, y);
            x++;
            if (x >= VGA_WIDTH) { x = 0; y++; }
        }
        pos++;
    }

    // compute cursor screen position
    int cursor_line = editor_get_line_number(editor.cursor_idx);
    int cursor_col_in_line = editor_get_column_number(editor.cursor_idx);
    if (cursor_line >= editor.top_row && cursor_line < editor.top_row + editor.window_rows) {
        editor.cursor_row = cursor_line - editor.top_row;
        editor.cursor_col = cursor_col_in_line;
        if (editor.cursor_col >= VGA_WIDTH) editor.cursor_col = VGA_WIDTH - 1;
    } else {
        // cursor out of view -> scroll
        editor.top_row = cursor_line;
        if (editor.top_row + editor.window_rows > editor_get_line_number(editor.size))
            editor.top_row = editor_get_line_number(editor.size) - editor.window_rows;
        if (editor.top_row < 0) editor.top_row = 0;
        editor_render();
        return;
    }

    // status bar (last line)
    vga_set_color(COLOR_WHITE, COLOR_BLUE);
    for (int x = 0; x < VGA_WIDTH; x++)
        vga_putchar_at(' ', vga_get_color(), x, VGA_HEIGHT - 1);

    char status[80];
    int len = 0;
    // mode
    if (editor.mode == MODE_NORMAL)
        len += snprintf(status + len, sizeof(status) - len, "-NORMAL- ");
    else
        len += snprintf(status + len, sizeof(status) - len, "-INSERT- ");

    // filename
    if (editor.filepath)
        len += snprintf(status + len, sizeof(status) - len, "%s", editor.filepath);
    else
        len += snprintf(status + len, sizeof(status) - len, "[No Name]");

    // dirty flag
    if (editor.dirty)
        len += snprintf(status + len, sizeof(status) - len, " +");

    // line / column
    len += snprintf(status + len, sizeof(status) - len, "  Ln %d, Col %d",
                    cursor_line, cursor_col_in_line + 1);

    if (len > VGA_WIDTH) len = VGA_WIDTH;
    for (int x = 0; x < len; x++)
        vga_putchar_at(status[x], vga_get_color(), x, VGA_HEIGHT - 1);

    vga_set_color(COLOR_WHITE, COLOR_BLACK);

    // hardware cursor
    u16 pos_cursor = editor.cursor_row * VGA_WIDTH + editor.cursor_col;
    __asm__ __volatile__(
        "mov $0x0F, %%dx\n"
        "mov $0x0E, %%al\n"
        "out %%al, %%dx\n"
        "inc %%dx\n"
        "mov %0, %%al\n"
        "out %%al, %%dx\n"
        "dec %%dx\n"
        "mov $0x0F, %%al\n"
        "out %%al, %%dx\n"
        "inc %%dx\n"
        "mov %1, %%al\n"
        "out %%al, %%dx\n"
        : : "r"((pos_cursor >> 8) & 0xFF), "r"(pos_cursor & 0xFF)
        : "eax", "edx", "memory");
}

// ----- editing operations -----
static inline void editor_insert_char(char c) {
    if (editor.size + 2 > editor.capacity) {
        size_t new_cap = editor.capacity * 2;
        char* new = (char*)realloc(editor.content, new_cap);
        if (!new) return;
        editor.content = new;
        editor.capacity = new_cap;
    }
    memmove(editor.content + editor.cursor_idx + 1,
            editor.content + editor.cursor_idx,
            editor.size - editor.cursor_idx + 1);
    editor.content[editor.cursor_idx] = c;
    editor.size++;
    editor.cursor_idx++;
    editor.dirty = 1;
    editor_render();
}

static inline void editor_backspace(void) {
    if (editor.cursor_idx == 0) return;
    editor.cursor_idx--;
    memmove(editor.content + editor.cursor_idx,
            editor.content + editor.cursor_idx + 1,
            editor.size - editor.cursor_idx);
    editor.size--;
    editor.dirty = 1;
    editor_render();
}

static inline void editor_delete_char(void) {
    if (editor.cursor_idx >= editor.size) return;
    memmove(editor.content + editor.cursor_idx,
            editor.content + editor.cursor_idx + 1,
            editor.size - editor.cursor_idx);
    editor.size--;
    editor.dirty = 1;
    editor_render();
}

// ----- movement -----
static inline void editor_move_left(void) {
    if (editor.cursor_idx > 0) {
        editor.cursor_idx--;
        editor_render();
    }
}
static inline void editor_move_right(void) {
    if (editor.cursor_idx < editor.size) {
        editor.cursor_idx++;
        editor_render();
    }
}
static inline void editor_move_up(void) {
    if (editor.cursor_idx == 0) return;
    size_t line_start = editor_get_line_start(editor.cursor_idx);
    if (line_start == 0) return; // first line
    size_t prev_line_end = line_start - 1;
    size_t prev_line_start = editor_get_line_start(prev_line_end);
    int col = editor_get_column_number(editor.cursor_idx);
    size_t new_idx = prev_line_start;
    for (int i = 0; i < col && new_idx < prev_line_end && editor.content[new_idx] != '\n'; i++)
        new_idx++;
    editor.cursor_idx = new_idx;
    editor_render();
}
static inline void editor_move_down(void) {
    size_t line_end = editor_get_line_end(editor.cursor_idx);
    if (line_end >= editor.size) return;
    size_t next_line_start = line_end + 1;
    if (next_line_start >= editor.size) return;
    size_t next_line_end = editor_get_line_end(next_line_start);
    int col = editor_get_column_number(editor.cursor_idx);
    size_t new_idx = next_line_start;
    for (int i = 0; i < col && new_idx < next_line_end; i++)
        new_idx++;
    editor.cursor_idx = new_idx;
    editor_render();
}
static inline void editor_move_home(void) {
    editor.cursor_idx = editor_get_line_start(editor.cursor_idx);
    editor_render();
}
static inline void editor_move_end(void) {
    editor.cursor_idx = editor_get_line_end(editor.cursor_idx);
    editor_render();
}
static inline void editor_move_top(void) {
    editor.cursor_idx = 0;
    editor.top_row = 0;
    editor_render();
}
static inline void editor_move_bottom(void) {
    editor.cursor_idx = editor.size;
    editor.top_row = editor_get_line_number(editor.size) - editor.window_rows;
    if (editor.top_row < 0) editor.top_row = 0;
    editor_render();
}

// ----- file I/O -----
static inline int editor_save(void) {
    if (!editor.filepath) return -1;
    ssize_t n = fs_write(editor.filepath, editor.content, editor.size, 0);
    if (n != (ssize_t)editor.size) return -1;
    editor.dirty = 0;
    editor_render();
    return 0;
}

static inline int editor_quit(void) {
    return editor.dirty ? -1 : 0;
}

// ----- command handling (colon mode) -----
static inline void editor_handle_command(const char* cmd) {
    if (strcmp(cmd, "w") == 0) {
        editor_save();
    } else if (strcmp(cmd, "q") == 0) {
        if (editor_quit() == 0) {
            editor_exit_requested = 1;
        }
    } else if (strcmp(cmd, "wq") == 0) {
        if (editor_save() == 0) {
            editor_exit_requested = 1;
        }
    } else if (strcmp(cmd, "q!") == 0) {
        editor_exit_requested = 1;
    }
    editor_render();
}

// ----- normal mode key handling -----
static inline void editor_handle_normal(char key) {
    static int g_pending = 0;
    switch (key) {
        case 'h': editor_move_left(); break;
        case 'j': editor_move_down(); break;
        case 'k': editor_move_up(); break;
        case 'l': editor_move_right(); break;
        case '0': editor_move_home(); break;
        case '$': editor_move_end(); break;
        case 'g':
            if (!g_pending) g_pending = 1;
            else { editor_move_top(); g_pending = 0; }
            break;
        case 'G': editor_move_bottom(); break;
        case 'x': editor_delete_char(); break;
        case 'i': editor.mode = MODE_INSERT; editor_render(); break;
        case 'a':
            editor_move_right();
            editor.mode = MODE_INSERT;
            editor_render();
            break;
        case ':': {
            // command line
            vga_set_color(COLOR_WHITE, COLOR_BLUE);
            for (int x = 0; x < VGA_WIDTH; x++)
                vga_putchar_at(' ', vga_get_color(), x, VGA_HEIGHT - 1);
            vga_puts(":");
            char cmd[32];
            int idx = 0;
            while (1) {
                char c = keyboard_read_char();
                if (c == '\n') {
                    cmd[idx] = '\0';
                    break;
                } else if (c == '\b') {
                    if (idx > 0) {
                        idx--;
                        vga_putchar_at(' ', vga_get_color(), 1 + idx, VGA_HEIGHT - 1);
                    }
                } else if (idx < sizeof(cmd)-1) {
                    cmd[idx++] = c;
                    vga_putchar_at(c, vga_get_color(), 1 + idx - 1, VGA_HEIGHT - 1);
                }
            }
            editor_handle_command(cmd);
            editor_render();
            break;
        }
        default: break;
    }
}

// ----- insert mode key handling -----
static inline void editor_handle_insert(char key) {
    if (key == '\b') {
        editor_backspace();
    } else if (key == '\n') {
        editor_insert_char('\n');
    } else if (key == '\x1b') { // ESC
        editor.mode = MODE_NORMAL;
        editor_render();
    } else {
        editor_insert_char(key);
    }
}

// ----- main editor loop -----
static inline void editor_run(void) {
    editor_exit_requested = 0;
    editor_render();
    while (!editor_exit_requested) {
        char key = keyboard_read_char();
        if (editor.mode == MODE_NORMAL)
            editor_handle_normal(key);
        else
            editor_handle_insert(key);
    }
}

// ----- initialize editor with a file (or empty buffer) -----
static inline int editor_init(const char* path) {
    editor.filepath = NULL;
    editor.content = NULL;
    editor.size = 0;
    editor.capacity = 0;
    editor.cursor_idx = 0;
    editor.cursor_row = 0;
    editor.cursor_col = 0;
    editor.top_row = 0;
    editor.window_rows = VGA_HEIGHT - 1;
    editor.mode = MODE_NORMAL;
    editor.dirty = 0;

    if (path) {
        size_t len = strlen(path);
        editor.filepath = (char*)malloc(len + 1);
        if (!editor.filepath) return -1;
        strcpy(editor.filepath, path);

        if (fs_exists(path) && fs_is_file(path)) {
            editor.size = fs_get_size(path);
            editor.capacity = editor.size + 256;
            editor.content = (char*)malloc(editor.capacity);
            if (!editor.content) { free(editor.filepath); return -1; }
            ssize_t n = fs_read(path, editor.content, editor.size, 0);
            if (n != (ssize_t)editor.size) {
                free(editor.content);
                free(editor.filepath);
                return -1;
            }
            editor.content[editor.size] = '\0';
        } else {
            editor.capacity = 256;
            editor.content = (char*)calloc(1, editor.capacity);
            if (!editor.content) { free(editor.filepath); return -1; }
            editor.size = 0;
            editor.content[0] = '\0';
            editor.dirty = 1;
        }
    } else {
        editor.filepath = NULL;
        editor.capacity = 256;
        editor.content = (char*)calloc(1, editor.capacity);
        if (!editor.content) return -1;
        editor.size = 0;
        editor.content[0] = '\0';
        editor.dirty = 1;
    }

    // ensure cursor and top_row are valid
    if (editor.cursor_idx > editor.size) editor.cursor_idx = editor.size;
    editor_render();
    return 0;
}

// ----- start editor on a given file (or NULL for new buffer) -----
static inline int editor_start(const char* path) {
    if (editor_init(path) != 0) return -1;
    editor_run();
    // cleanup
    if (editor.content) free(editor.content);
    if (editor.filepath) free(editor.filepath);
    return 0;
}

// ============================================================================
// Simple shell to interpret "FoxTXT /path"
// ============================================================================

static inline void editor_shell_clear(void) {
    vga_clear();
    vga_set_color(COLOR_WHITE, COLOR_BLACK);
}

static inline void editor_shell_prompt(void) {
    vga_puts("FoxTXT Shell> ");
}

static inline void editor_shell_run(void) {
    editor_shell_clear();
    vga_puts("Welcome to FoxTXT Shell\n");
    vga_puts("Type 'FoxTXT /path/to/file' to edit a file\n");
    vga_puts("Type 'ls' to list root directory, 'cat /file' to view\n");
    vga_puts("Type 'exit' to quit\n");

    while (1) {
        editor_shell_prompt();
        char line[256];
        int idx = 0;
        while (1) {
            char c = keyboard_read_char();
            if (c == '\n') {
                line[idx] = '\0';
                vga_putchar('\n');
                break;
            } else if (c == '\b') {
                if (idx > 0) {
                    idx--;
                    vga_putchar('\b'); vga_putchar(' '); vga_putchar('\b');
                }
            } else if (idx < sizeof(line)-1) {
                line[idx++] = c;
                vga_putchar(c);
            }
        }

        // parse command
        char* cmd = line;
        while (*cmd == ' ') cmd++;
        if (strlen(cmd) == 0) continue;

        if (strncmp(cmd, "FoxTXT ", 7) == 0) {
            char* path = cmd + 7;
            while (*path == ' ') path++;
            if (strlen(path) > 0) {
                vga_puts("Starting FoxTXT editor...\n");
                editor_start(path);
                editor_shell_clear();
                vga_puts("Returned to shell.\n");
            } else {
                vga_puts("Usage: FoxTXT /path/to/file\n");
            }
        } else if (strcmp(cmd, "ls") == 0) {
            char** list = NULL;
            size_t count = 0;
            if (fs_list_dir("/", &list, &count) == 0) {
                for (size_t i = 0; i < count; i++) {
                    vga_puts(list[i]);
                    vga_putchar('\n');
                    free(list[i]);
                }
                free(list);
            } else {
                vga_puts("Cannot list root directory\n");
            }
        } else if (strncmp(cmd, "cat ", 4) == 0) {
            char* path = cmd + 4;
            while (*path == ' ') path++;
            if (fs_exists(path) && fs_is_file(path)) {
                char buf[512];
                ssize_t n = fs_read(path, buf, sizeof(buf)-1, 0);
                if (n > 0) {
                    buf[n] = '\0';
                    vga_puts(buf);
                    vga_putchar('\n');
                }
            } else {
                vga_puts("File not found\n");
            }
        } else if (strcmp(cmd, "exit") == 0) {
            vga_puts("Goodbye.\n");
            break;
        } else {
            vga_puts("Unknown command. Available: FoxTXT, ls, cat, exit\n");
        }
    }
}

#endif // __FOXOS_FILE_EDITOR_H