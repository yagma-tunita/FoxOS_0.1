#ifndef __FOXOS_LIBC_MALLOC_H
#define __FOXOS_LIBC_MALLOC_H

#include "../common/types.h"

typedef struct block {
    size_t size;
    struct block* next;
    struct block* prev;
    u8 used;
} block_t;

extern u32 _kernel_heap;
extern u32 _kernel_heap_end;

static block_t* heap_start = NULL;
static block_t* heap_end = NULL;

static inline void __attribute__((always_inline)) _init_heap() {
    heap_start = (block_t*)&_kernel_heap;
    heap_start->size = (size_t)&_kernel_heap_end - (size_t)&_kernel_heap - sizeof(block_t);
    heap_start->used = 0;
    heap_start->next = NULL;
    heap_start->prev = NULL;
    heap_end = heap_start;
}

static inline block_t* __attribute__((always_inline)) _find_free_block(size_t size) {
    block_t* curr = heap_start;
    while (curr) {
        if (!curr->used && curr->size >= size) return curr;
        curr = curr->next;
    }
    return NULL;
}

static inline void __attribute__((always_inline)) _split_block(block_t* block, size_t size) {
    if (block->size - size > sizeof(block_t) + 8) {
        block_t* new_block = (block_t*)((u8*)block + sizeof(block_t) + size);
        new_block->size = block->size - size - sizeof(block_t);
        new_block->used = 0;
        new_block->next = block->next;
        new_block->prev = block;
        if (new_block->next) new_block->next->prev = new_block;
        else heap_end = new_block;
        block->size = size;
        block->next = new_block;
    }
}

static inline void __attribute__((always_inline)) _merge_free_block(block_t* block) {
    if (block->prev && !block->prev->used) {
        block->prev->size += sizeof(block_t) + block->size;
        block->prev->next = block->next;
        if (block->next) block->next->prev = block->prev;
        else heap_end = block->prev;
        block = block->prev;
    }
    if (block->next && !block->next->used) {
        block->size += sizeof(block_t) + block->next->size;
        block->next = block->next->next;
        if (block->next) block->next->prev = block;
        else heap_end = block;
    }
}

static inline void* __attribute__((always_inline)) malloc(size_t size) {
    if (!size) return NULL;
    if (!heap_start) _init_heap();

    size = (size + 7) & ~7;
    block_t* block = _find_free_block(size);
    if (!block) return NULL;

    block->used = 1;
    _split_block(block, size);
    return (u8*)block + sizeof(block_t);
}

static inline void __attribute__((always_inline)) free(void* ptr) {
    if (!ptr) return;
    block_t* block = (block_t*)((u8*)ptr - sizeof(block_t));
    block->used = 0;
    _merge_free_block(block);
}

static inline void* __attribute__((always_inline)) realloc(void* ptr, size_t size) {
    if (!ptr) return malloc(size);
    if (!size) { free(ptr); return NULL; }
    block_t* block = (block_t*)((u8*)ptr - sizeof(block_t));
    size_t aligned = (size + 7) & ~7;
    if (block->size >= aligned) {
        _split_block(block, aligned);
        return ptr;
    }
    void* new_ptr = malloc(aligned);
    if (!new_ptr) return NULL;
    size_t copy_size = (block->size < aligned) ? block->size : aligned;
    for (size_t i = 0; i < copy_size; i++)
        ((u8*)new_ptr)[i] = ((u8*)ptr)[i];
    free(ptr);
    return new_ptr;
}

static inline void* __attribute__((always_inline)) calloc(size_t num, size_t size) {
    size_t total = num * size;
    void* ptr = malloc(total);
    if (!ptr) return NULL;
    for (size_t i = 0; i < total; i++)
        ((u8*)ptr)[i] = 0;
    return ptr;
}

static inline void __attribute__((always_inline)) malloc_init() {
    if (!heap_start) _init_heap();
}

#endif