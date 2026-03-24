#ifndef __FOXOS_FILE_FS_H
#define __FOXOS_FILE_FS_H

#include "../common/types.h"
#include "../common/list.h"
#include "../libc/malloc.h"
#include "../libc/string.h"
#include "../drivers/vga.h"  // optional for debug

typedef enum {
    FS_FILE,
    FS_DIRECTORY
} fs_node_type_t;

typedef struct fs_node {
    char* name;
    fs_node_type_t type;
    size_t size;
    void* data;
    Node* list_node;
    struct fs_node* parent;
} fs_node_t;

static fs_node_t* root = NULL;

static inline fs_node_t* _fs_create_node(const char* name, fs_node_type_t type, fs_node_t* parent);
static inline int _fs_add_child(fs_node_t* parent, fs_node_t* child);
static inline fs_node_t* _fs_find_node(fs_node_t* dir, const char* name);
static inline fs_node_t* _fs_resolve_path(const char* path);
static inline void _fs_free_node(fs_node_t* node);

static inline void fs_init(void) {
    if (root == NULL) {
        root = _fs_create_node("/", FS_DIRECTORY, NULL);
        root->parent = root;
    }
}

static inline fs_node_t* _fs_create_node(const char* name, fs_node_type_t type, fs_node_t* parent) {
    if (!name) return NULL;
    fs_node_t* node = (fs_node_t*)malloc(sizeof(fs_node_t));
    if (!node) return NULL;
    node->name = (char*)malloc(strlen(name) + 1);
    if (!node->name) {
        free(node);
        return NULL;
    }
    strcpy(node->name, name);
    node->type = type;
    node->size = 0;
    node->data = NULL;
    node->list_node = NULL;
    node->parent = parent;
    if (type == FS_DIRECTORY) {
        node->data = NULL;
    }
    return node;
}

static inline int _fs_add_child(fs_node_t* parent, fs_node_t* child) {
    if (!parent || parent->type != FS_DIRECTORY || !child) return -1;
    Node* child_node = list_create_node(child);
    if (!child_node) return -1;
    parent->data = list_push_back((Node*)parent->data, child_node);
    child->list_node = child_node;
    return 0;
}

static inline fs_node_t* _fs_find_node(fs_node_t* dir, const char* name) {
    if (!dir || dir->type != FS_DIRECTORY || !name) return NULL;
    Node* curr = (Node*)dir->data;
    while (curr) {
        fs_node_t* node = (fs_node_t*)curr->data;
        if (node && strcmp(node->name, name) == 0)
            return node;
        curr = curr->next;
    }
    return NULL;
}

static inline fs_node_t* _fs_resolve_path(const char* path) {
    if (!path || !root) return NULL;
    if (path[0] != '/') return NULL;
    const char* p = path + 1;
    fs_node_t* current = root;
    while (*p) {
        const char* start = p;
        while (*p && *p != '/') p++;
        size_t len = p - start;
        if (len == 0) {
            if (*p == '/') p++;
            continue;
        }
        char* comp = (char*)malloc(len + 1);
        if (!comp) return NULL;
        memcpy(comp, start, len);
        comp[len] = '\0';
        fs_node_t* next = _fs_find_node(current, comp);
        free(comp);
        if (!next) return NULL;
        if (next->type != FS_DIRECTORY && *p == '/') {
            return NULL;
        }
        current = next;
        if (*p == '/') p++;
    }
    return current;
}

static inline void _fs_free_node(fs_node_t* node) {
    if (!node) return;
    if (node->type == FS_DIRECTORY && node->data) {
        Node* curr = (Node*)node->data;
        while (curr) {
            Node* next = curr->next;
            fs_node_t* child = (fs_node_t*)curr->data;
            if (child) {
                if (child->list_node) {
                    child->list_node = NULL;
                }
                _fs_free_node(child);
            }
            free(curr);
            curr = next;
        }
        node->data = NULL;
    }
    else if (node->type == FS_FILE && node->data) {
        free(node->data);
        node->data = NULL;
    }
    if (node->name) free(node->name);
    free(node);
}

static inline int fs_create_file(const char* path) {
    if (!path) return -1;
    char* path_copy = (char*)malloc(strlen(path) + 1);
    if (!path_copy) return -1;
    strcpy(path_copy, path);
    char* last_slash = strrchr(path_copy, '/');
    if (!last_slash) {
        free(path_copy);
        return -1;
    }
    *last_slash = '\0';
    const char* parent_path = (last_slash == path_copy) ? "/" : path_copy;
    const char* filename = last_slash + 1;
    if (!*filename) {
        free(path_copy);
        return -1;
    }
    fs_node_t* parent = _fs_resolve_path(parent_path);
    if (!parent || parent->type != FS_DIRECTORY) {
        free(path_copy);
        return -1;
    }
    if (_fs_find_node(parent, filename)) {
        free(path_copy);
        return -1;
    }
    fs_node_t* file = _fs_create_node(filename, FS_FILE, parent);
    if (!file) {
        free(path_copy);
        return -1;
    }
    file->data = NULL;
    file->size = 0;
    if (_fs_add_child(parent, file) != 0) {
        _fs_free_node(file);
        free(path_copy);
        return -1;
    }
    free(path_copy);
    return 0;
}

static inline int fs_create_dir(const char* path) {
    if (!path) return -1;
    char* path_copy = (char*)malloc(strlen(path) + 1);
    if (!path_copy) return -1;
    strcpy(path_copy, path);
    char* last_slash = strrchr(path_copy, '/');
    if (!last_slash) {
        free(path_copy);
        return -1;
    }
    *last_slash = '\0';
    const char* parent_path = (last_slash == path_copy) ? "/" : path_copy;
    const char* dirname = last_slash + 1;
    if (!*dirname) {
        free(path_copy);
        return -1;
    }
    fs_node_t* parent = _fs_resolve_path(parent_path);
    if (!parent || parent->type != FS_DIRECTORY) {
        free(path_copy);
        return -1;
    }
    if (_fs_find_node(parent, dirname)) {
        free(path_copy);
        return -1;
    }
    fs_node_t* dir = _fs_create_node(dirname, FS_DIRECTORY, parent);
    if (!dir) {
        free(path_copy);
        return -1;
    }
    dir->data = NULL;
    if (_fs_add_child(parent, dir) != 0) {
        _fs_free_node(dir);
        free(path_copy);
        return -1;
    }
    free(path_copy);
    return 0;
}

static inline int fs_delete(const char* path) {
    fs_node_t* node = _fs_resolve_path(path);
    if (!node) return -1;
    if (node == root) return -1;
    if (node->type == FS_DIRECTORY && node->data != NULL) {
        Node* curr = (Node*)node->data;
        if (curr) return -1;
    }
    fs_node_t* parent = node->parent;
    if (parent && parent->type == FS_DIRECTORY) {
        parent->data = list_erase_node((Node*)parent->data, node->list_node);
        node->list_node = NULL;
    }
    _fs_free_node(node);
    return 0;
}

static inline ssize_t fs_read(const char* path, void* buf, size_t count, size_t offset) {
    fs_node_t* node = _fs_resolve_path(path);
    if (!node || node->type != FS_FILE) return -1;
    if (!buf || offset > node->size) return 0;
    size_t available = node->size - offset;
    size_t to_read = (count < available) ? count : available;
    if (to_read == 0) return 0;
    memcpy(buf, (u8*)node->data + offset, to_read);
    return to_read;
}

static inline ssize_t fs_write(const char* path, const void* buf, size_t count, size_t offset) {
    fs_node_t* node = _fs_resolve_path(path);
    if (!node || node->type != FS_FILE) return -1;
    if (!buf || count == 0) return 0;
    size_t new_size = offset + count;
    if (new_size > node->size) {
        void* new_data = realloc(node->data, new_size);
        if (!new_data) return -1;
        node->data = new_data;
        if (new_size > node->size) {
            memset((u8*)node->data + node->size, 0, new_size - node->size);
        }
        node->size = new_size;
    }
    memcpy((u8*)node->data + offset, buf, count);
    return count;
}

static inline size_t fs_get_size(const char* path) {
    fs_node_t* node = _fs_resolve_path(path);
    if (!node || node->type != FS_FILE) return 0;
    return node->size;
}

static inline int fs_is_file(const char* path) {
    fs_node_t* node = _fs_resolve_path(path);
    return (node && node->type == FS_FILE) ? 1 : 0;
}

static inline int fs_is_dir(const char* path) {
    fs_node_t* node = _fs_resolve_path(path);
    return (node && node->type == FS_DIRECTORY) ? 1 : 0;
}

static inline int fs_exists(const char* path) {
    return (_fs_resolve_path(path) != NULL) ? 1 : 0;
}

static inline int fs_is_ft_file(const char* path) {
    if (!path) return 0;
    size_t len = strlen(path);
    if (len < 3) return 0;
    return (strcmp(path + len - 3, ".ft") == 0) ? 1 : 0;
}

static inline int fs_list_dir(const char* path, char*** list, size_t* count) {
    if (!list || !count) return -1;
    *list = NULL;
    *count = 0;
    fs_node_t* dir = _fs_resolve_path(path);
    if (!dir || dir->type != FS_DIRECTORY) return -1;
    Node* curr = (Node*)dir->data;
    while (curr) {
        fs_node_t* node = (fs_node_t*)curr->data;
        if (node) {
            char** new_list = (char**)realloc(*list, (*count + 1) * sizeof(char*));
            if (!new_list) {
                for (size_t i = 0; i < *count; i++) free((*list)[i]);
                free(*list);
                *list = NULL;
                *count = 0;
                return -1;
            }
            *list = new_list;
            (*list)[*count] = (char*)malloc(strlen(node->name) + 1);
            if (!(*list)[*count]) {
                for (size_t i = 0; i < *count; i++) free((*list)[i]);
                free(*list);
                *list = NULL;
                *count = 0;
                return -1;
            }
            strcpy((*list)[*count], node->name);
            (*count)++;
        }
        curr = curr->next;
    }
    return 0;
}

static inline fs_node_t* fs_get_node(const char* path) {
    return _fs_resolve_path(path);
}

#endif