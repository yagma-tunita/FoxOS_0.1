#ifndef __FOXOS_COMMON_LIST_H
#define __FOXOS_COMMON_LIST_H

#include "types.h"
#include "utils.h"
#include "../libc/malloc.h"

typedef struct Node
{
    struct Node* prev;
    struct Node* next;
    struct Node* lower_link;
    void* data;
    size_t lower_link_size;
} Node;

static inline Node* list_create_node(void* data)
{
    Node* node = (Node*)malloc(sizeof(Node));
    if (node == NULL) return NULL;
    node->prev = NULL;
    node->next = NULL;
    node->lower_link = NULL;
    node->data = data;
    node->lower_link_size = 0;
    return node;
}

static inline size_t list_length(Node* head);
static inline void list_clear(Node* head)
{
    if (head == NULL) return;
    Node* curr = head;
    while (curr != NULL)
    {
        Node* next = curr->next;
        if (curr->lower_link != NULL)
            list_clear(curr->lower_link);
        if (curr->data != NULL)
            free(curr->data);
        free(curr);
        curr = next;
    }
}

static inline void list_init(Node* head)
{
    if (head == NULL) return;
    head->prev = NULL;
    head->next = NULL;
    head->lower_link = NULL;
    head->data = NULL;
    head->lower_link_size = 0;
}

static inline Node* list_push_back(Node* head, Node* target)
{
    if (target == NULL) return head;
    if (head == NULL) return target;
    Node* p = head;
    while (p->next != NULL) p = p->next;
    p->next = target;
    target->prev = p;
    return head;
}

static inline Node* list_push_front(Node* head, Node* target)
{
    if (target == NULL) return head;
    if (head == NULL) return target;
    target->next = head;
    head->prev = target;
    return target;
}

static inline Node* list_add_child_front(Node* father, Node* child)
{
    if (father == NULL || child == NULL) return NULL;
    father->lower_link = list_push_front(father->lower_link, child);
    father->lower_link_size = list_length(father->lower_link);
    return father->lower_link;
}

static inline Node* list_add_child_back(Node* father, Node* child)
{
    if (father == NULL || child == NULL) return NULL;
    father->lower_link = list_push_back(father->lower_link, child);
    father->lower_link_size = list_length(father->lower_link);
    return father->lower_link;
}

static inline Node** list_find_all(Node* head, void* data)
{
    if (head == NULL || data == NULL) return NULL;
    Node** result = NULL;
    size_t result_count = 0;

    Node** queue = NULL;
    size_t queue_size = 0;
    size_t queue_cap = 0;

#define queue_push(node) do { \
        if(queue_size >= queue_cap) { \
            queue_cap = queue_cap ? queue_cap * 2 : 16; \
            Node** new_q = (Node**)realloc(queue, queue_cap * sizeof(Node*)); \
            if(!new_q) goto cleanup; \
            queue = new_q; \
        } \
        queue[queue_size++] = node; \
    } while(0)

    queue_push(head);

    while (queue_size > 0) {
        Node* curr = queue[--queue_size];
        Node* walk = curr;
        while (walk != NULL) {
            if (walk->data == data) {
                Node** new_res = (Node**)realloc(result, (result_count + 2) * sizeof(Node*));
                if (!new_res) goto cleanup;
                result = new_res;
                result[result_count++] = walk;
                result[result_count] = NULL;
            }
            if (walk->lower_link != NULL)
                queue_push(walk->lower_link);
            walk = walk->next;
        }
    }

    free(queue);
    if (result_count == 0) {
        free(result);
        return NULL;
    }
    return result;

cleanup:
    free(queue);
    free(result);
    return NULL;
#undef queue_push
}

static inline Node* list_insert(Node* head, void* data, Node* node, int mode)
{
    if (data == NULL || node == NULL) return head;
    if (head == NULL) return node;
    Node* p = head;
    while (p != NULL)
    {
        if (p->data == data)
        {
            if (mode)
            {
                node->prev = p;
                node->next = p->next;
                if (p->next) p->next->prev = node;
                p->next = node;
            }
            else
            {
                node->next = p;
                node->prev = p->prev;
                if (p->prev) p->prev->next = node;
                else head = node;
                p->prev = node;
            }
            return head;
        }
        p = p->next;
    }
    return list_push_back(head, node);
}

static inline Node* list_erase_first(Node* head, void* data)
{
    if (head == NULL || data == NULL) return head;
    Node* p = head;
    while (p != NULL)
    {
        if (p->data == data)
        {
            if (p->prev) p->prev->next = p->next;
            else head = p->next;
            if (p->next) p->next->prev = p->prev;
            void* tmp_data = p->data;
            p->data = NULL;
            list_clear(p);
            if (tmp_data) free(tmp_data);
            return head;
        }
        p = p->next;
    }
    return head;
}

static inline Node* list_find_first(Node* head, void* data)
{
    if (head == NULL || data == NULL) return NULL;
    Node* curr = head;
    while (curr != NULL)
    {
        if (curr->data == data) return curr;
        Node* temp = list_find_first(curr->lower_link, data);
        if (temp) return temp;
        curr = curr->next;
    }
    return NULL;
}

static inline Node* list_find_last(Node* head, void* data)
{
    if (head == NULL || data == NULL) return NULL;
    Node* curr = head;
    Node* target = NULL;
    while (curr != NULL)
    {
        Node* temp = list_find_last(curr->lower_link, data);
        if (temp) target = temp;
        if (curr->data == data) target = curr;
        curr = curr->next;
    }
    return target;
}

static inline Node* list_erase_node(Node* head, Node* target)
{
    if (head == NULL || target == NULL) return head;
    if (target->prev) target->prev->next = target->next;
    if (target->next) target->next->prev = target->prev;
    if (target->prev == NULL) head = target->next;
    void* tmp_data = target->data;
    target->data = NULL;
    list_clear(target);
    if (tmp_data) free(tmp_data);
    return head;
}

static inline size_t list_length(Node* head)
{
    size_t sum = 0;
    Node* p = head;
    while (p) { sum++; p = p->next; }
    return sum;
}

static inline Node* list_at(Node* head, size_t index)
{
    if (head == NULL) return NULL;
    Node* curr = head;
    size_t i = 0;
    while (curr && i < index) { curr = curr->next; i++; }
    return curr;
}

static inline int list_is_empty(Node* head)
{
    return head == NULL;
}

static inline size_t list_length_lowerlink(Node* head)
{
    if (head == NULL) return 0;
    size_t len = list_length(head->lower_link);
    head->lower_link_size = len;
    return len;
}

static inline Node* list_replace(Node* node, void* data)
{
    if (node == NULL) return NULL;
    if (node->data != NULL) free(node->data);
    node->data = data;
    return node;
}

static inline Node* list_erase_all(Node* head, void* data)
{
    if (head == NULL || data == NULL) return head;
    Node* curr = head;
    Node* next;
    while (curr)
    {
        next = curr->next;
        if (curr->data == data)
            head = list_erase_node(head, curr);
        curr = next;
    }
    return head;
}

static inline Node* list_get_last(Node* head)
{
    if (head == NULL) return NULL;
    while (head->next) head = head->next;
    return head;
}

static inline Node* list_at_lowerlink(Node* parent, size_t index)
{
    if (parent == NULL) return NULL;
    return list_at(parent->lower_link, index);
}

static inline void list_clear_lowerlink(Node* parent)
{
    if (parent == NULL) return;
    list_clear(parent->lower_link);
    parent->lower_link = NULL;
    parent->lower_link_size = 0;
}

static inline Node* list_erase_last(Node* head)
{
    if (head == NULL) return NULL;
    return list_erase_node(head, list_get_last(head));
}

#endif