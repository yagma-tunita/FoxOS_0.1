#ifndef __FOXOS_ARCH_STACK_H
#define __FOXOS_ARCH_STACK_H

#include "../../common/types.h"
#include "../../common/list.h"
#include "../../libc/malloc.h"

typedef struct stack
{
    u8* base;
    u8* top;
    size_t   size;
    Node* node;
} stack;

static stack* curr_stack;
static Node* stack_list_head;

static inline void stack_init(void)
{
    curr_stack = NULL;
    stack_list_head = NULL;
}

static inline stack* stack_create(size_t size)
{
    if (size == 0) size = 0x1000;
    stack* st = (stack*)malloc(sizeof(stack));
    if (st == NULL) return NULL;

    st->base = (u8*)malloc(size);
    if (st->base == NULL)
    {
        free(st);
        return NULL;
    }

    st->size = size;
    st->top = st->base + size;
    st->node = list_create_node(st);
    if (st->node == NULL) {
        free(st->base);
        free(st);
        return NULL;
    }

    stack_list_head = list_push_back(stack_list_head, st->node);
    curr_stack = st;
    return st;
}

static inline void stack_destroy(stack* st)
{
    if (st == NULL) return;
    if (st->node) {
        st->node->data = NULL;
        stack_list_head = list_erase_node(stack_list_head, st->node);
        st->node = NULL;
    }
    free(st->base);
    free(st);
    if (curr_stack == st) curr_stack = NULL;
}

static inline stack* stack_get_current(void)
{
    return curr_stack;
}

static inline void stack_switch(stack* st)
{
    if (st == NULL) return;
    if (curr_stack != NULL) {
        __asm__ __volatile__("movl %%esp, %0" : "=r"(curr_stack->top));
        __asm__ __volatile__("movl %%ebp, %0" : "=r"(curr_stack->base));
    }
    curr_stack = st;
    __asm__ __volatile__("movl %0, %%esp" : : "r"(st->top));
    __asm__ __volatile__("movl %0, %%ebp" : : "r"(st->base));
}

static inline int stack_is_valid(stack* st)
{
    if (st == NULL) return 0;
    if (st->base == NULL || st->top < st->base) return 0;
    return 1;
}

static inline int stack_check_overflow(void)
{
    if (curr_stack == NULL) return 1;
    u32 esp;
    __asm__ __volatile__("movl %%esp, %0" : "=r"(esp));
    return (esp < (u32)curr_stack->base) ? 1 : 0;
}

static inline void stack_reset(stack* st)
{
    if (!stack_is_valid(st)) return;
    st->top = st->base + st->size;
    if (st == curr_stack)
    {
        __asm__ __volatile__("movl %0, %%esp" : : "r"(st->top));
        __asm__ __volatile__("movl %0, %%ebp" : : "r"(st->base));
    }
}

static inline size_t stack_get_size(stack* st)
{
    if (!stack_is_valid(st)) return 0;
    return st->size;
}

static inline u8* stack_get_base(stack* st)
{
    if (!stack_is_valid(st)) return NULL;
    return st->base;
}

static inline u8* stack_get_top(stack* st)
{
    if (!stack_is_valid(st)) return NULL;
    return st->top;
}

static inline void stack_clear_all(void)
{
    Node* curr = stack_list_head;
    while (curr != NULL) {
        Node* next = curr->next;
        stack* st = (stack*)curr->data;
        if (st) {
            st->node = NULL;
            stack_destroy(st);
        }
        curr = next;
    }
    stack_list_head = NULL;
    curr_stack = NULL;
}

static inline size_t stack_get_used(stack* st)
{
    if (!stack_is_valid(st)) return 0;
    return (size_t)(st->base + st->size - st->top);
}

static inline size_t stack_get_free(stack* st)
{
    if (!stack_is_valid(st)) return 0;
    return st->size - stack_get_used(st);
}

static inline void stack_refresh_esp(void)
{
    if (curr_stack == NULL) return;
    __asm__ __volatile__("movl %0, %%esp" : : "r"(curr_stack->top));
    __asm__ __volatile__("movl %0, %%ebp" : : "r"(curr_stack->base));
}

static inline int stack_is_current(stack* st)
{
    if (!stack_is_valid(st)) return 0;
    return st == curr_stack;
}

#endif