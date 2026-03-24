#ifndef _FOXOS_LIBC_COMMON_H
#define _FOXOS_LIBC_COMMON_H

#include "../common/types.h"
#include "../common/utils.h"
#include "malloc.h"

static inline size_t strlen(const char* str) {
    if (!str) return 0;
    size_t len = 0;
    while (*str++) len++;
    return len;
}

static inline char* strchr(const char* str, int c) {
    if (!str) return NULL;
    unsigned char C = (unsigned char)c;
    while (*str) {
        if ((unsigned char)*str == C) return (char*)str;
        str++;
    }
    if (C == '\0') return (char*)str;
    return NULL;
}

static inline char* strrchr(const char* str, int c) {
    if (!str) return NULL;
    unsigned char C = (unsigned char)c;
    char* loc = NULL;
    while (1) {
        if ((unsigned char)*str == C) loc = (char*)str;
        if (*str == '\0') break;
        str++;
    }
    return loc;
}

static inline char* strcat(char* dest, const char* src) {
    if (!dest) return NULL;
    if (!src) return dest;
    char* p = dest;
    while (*p) p++;
    while ((*p++ = *src++));
    return dest;
}

static inline char* strncat(char* dest, const char* src, size_t len) {
    if (!dest) return NULL;
    if (len == 0 || !src) return dest;
    char* p = dest;
    while (*p) p++;
    while (len-- && (*p++ = *src++));
    *p = '\0';
    return dest;
}

static inline char* strcpy(char* dest, const char* src) {
    if (!dest) return NULL;
    if (!src) return dest;
    char* p = dest;
    while ((*p++ = *src++));
    return dest;
}

static inline char* strncpy(char* dest, const char* src, size_t len) {
    if (!dest) return NULL;
    if (!src || len == 0) return dest;
    char* p = dest;
    size_t i;
    for (i = 0; i < len && src[i]; i++)
        p[i] = src[i];
    for (; i < len; i++)
        p[i] = '\0';
    return dest;
}

static inline int strcmp(const char* str1, const char* str2) {
    if (!str1 && !str2) return 0;
    if (!str1) return -1;
    if (!str2) return 1;
    while (*str1 && *str2 && *str1 == *str2) {
        str1++;
        str2++;
    }
    return (unsigned char)*str1 - (unsigned char)*str2;
}

static inline int strncmp(const char* str1, const char* str2, size_t len) {
    if (!str1 && !str2) return 0;
    if (!str1) return -1;
    if (!str2) return 1;
    while (len-- && *str1 && *str2 && *str1 == *str2) {
        str1++;
        str2++;
    }
    if (len == (size_t)-1) return 0;
    return (unsigned char)*str1 - (unsigned char)*str2;
}

static inline char* strstr(const char* haystack, const char* needle) {
    if (!haystack || !needle) return NULL;
    size_t L_HAY = strlen(haystack);
    size_t L_NDL = strlen(needle);
    if (L_NDL == 0) return (char*)haystack;
    if (L_HAY < L_NDL) return NULL;

    size_t* next = (size_t*)malloc(L_NDL * sizeof(size_t));
    if (!next) {
        for (size_t i = 0; i <= L_HAY - L_NDL; i++) {
            if (memcmp(haystack + i, needle, L_NDL) == 0)
                return (char*)(haystack + i);
        }
        return NULL;
    }

    next[0] = 0;
    for (size_t i = 1, u = 0; i < L_NDL; i++) {
        while (u > 0 && needle[i] != needle[u])
            u = next[u - 1];
        if (needle[i] == needle[u])
            u++;
        next[i] = u;
    }

    size_t i = 0, u = 0;
    char* result = NULL;
    while (i < L_HAY) {
        if (u == L_NDL) {
            result = (char*)(haystack + i - u);
            break;
        }
        if (haystack[i] == needle[u]) {
            i++;
            u++;
        }
        else if (u > 0) {
            u = next[u - 1];
        }
        else {
            i++;
        }
    }
    if (u == L_NDL && !result)
        result = (char*)(haystack + i - u);
    free(next);
    return result;
}

static char* strtok_ctx = NULL;

static inline char* strtok(char* str, const char* delim) {
    if (str) strtok_ctx = str;
    if (!strtok_ctx) return NULL;

    char* token_start = strtok_ctx;
    while (*token_start && strchr(delim, *token_start)) token_start++;
    if (!*token_start) {
        strtok_ctx = NULL;
        return NULL;
    }

    char* token_end = token_start;
    while (*token_end && !strchr(delim, *token_end)) token_end++;
    if (*token_end) {
        *token_end = '\0';
        strtok_ctx = token_end + 1;
    } else {
        strtok_ctx = NULL;
    }
    return token_start;
}

#endif