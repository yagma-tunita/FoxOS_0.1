#ifndef __FOXOS_ARCH_TASK_H
#define __FOXOS_ARCH_TASK_H

#include "stack.h"
#include "../../common/list.h"
#include "../../common/types.h"

typedef struct task
{
    stack* task_stack;
    void (*entry)(void);
    Node* node;
} task;

static task* current_task;
static Node* task_list;

static inline void task_init(void)
{
    current_task = NULL;
    task_list = NULL;
    stack_init();
}

// Forward declaration for task_is_valid
static inline int task_is_valid(task* t);

static inline void _setup_task_stack(stack* st, void (*entry)(void))
{
    u32* sp = (u32*)st->top;
    *--sp = (u32)entry;
    u32 ret_addr_loc = (u32)sp;

    *--sp = 0; // edi
    *--sp = 0; // esi
    *--sp = 0; // ebp
    *--sp = ret_addr_loc; // esp
    *--sp = 0; // ebx
    *--sp = 0; // edx
    *--sp = 0; // ecx
    *--sp = 0; // eax

    st->top = (u8*)sp;
}

static inline task* task_create(void (*entry)(void), size_t stack_size)
{
    if (entry == NULL) return NULL;

    task* t = (task*)malloc(sizeof(task));
    if (t == NULL) return NULL;

    t->task_stack = stack_create(stack_size);
    if (t->task_stack == NULL)
    {
        free(t);
        return NULL;
    }

    t->entry = entry;
    t->node = list_create_node(t);
    if (t->node == NULL)
    {
        stack_destroy(t->task_stack);
        free(t);
        return NULL;
    }

    task_list = list_push_back(task_list, t->node);

    _setup_task_stack(t->task_stack, entry);

    if (current_task == NULL) current_task = t;
    return t;
}

static inline void _context_switch(task* old, task* new)
{
    if (old == new) return;
    __asm__ __volatile__(
        "pusha\n\t"
        "movl %%esp, %0\n\t"
        "movl %%ebp, %1\n\t"
        "movl %2, %%esp\n\t"
        "movl %3, %%ebp\n\t"
        "popa\n\t"
        "ret\n\t"
        : "=m"(old->task_stack->top), "=m"(old->task_stack->base)
        : "r"(new->task_stack->top), "r"(new->task_stack->base)
        : "memory"
    );
}

static inline void task_switch(task* t)
{
    if (t == NULL || !task_is_valid(t)) return;
    if (current_task == t) return;
    task* old = current_task;
    current_task = t;
    _context_switch(old, t);
}

static inline void task_destroy(task* t)
{
    if (t == NULL || !task_is_valid(t)) return;
    task_list = list_erase_node(task_list, t->node);
    stack_destroy(t->task_stack);
    free(t);
    if (current_task == t) current_task = NULL;
}

static inline task* task_get_current(void)
{
    return current_task;
}

static inline int task_is_valid(task* t)
{
    if (t == NULL) return 0;
    if (!stack_is_valid(t->task_stack)) return 0;
    return 1;
}

static inline int task_is_current(task* t)
{
    if (!task_is_valid(t)) return 0;
    return t == current_task;
}

static inline stack* task_get_stack(task* t)
{
    if (!task_is_valid(t)) return NULL;
    return t->task_stack;
}

static inline void (*task_get_entry(task* t))(void)
{
    if (!task_is_valid(t)) return NULL;
    return t->entry;
}

static inline void task_clear_all(void)
{
    list_clear(task_list);
    task_list = NULL;
    current_task = NULL;
    stack_clear_all();
}

static inline void task_yield(void)
{
    if (task_list == NULL || current_task == NULL) return;
    Node* next_node = current_task->node->next;
    if (next_node == NULL) next_node = task_list;
    task* next = (task*)next_node->data;
    if (next && next != current_task)
        task_switch(next);
}

#endif