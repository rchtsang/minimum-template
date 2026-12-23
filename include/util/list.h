/* Intrusive doubly linked list. Since HW3. [supplied] */
#ifndef UTIL_LIST_H
#define UTIL_LIST_H

#include <stdbool.h>
#include <stddef.h>

struct list_node {
    struct list_node *prev, *next;
};

struct list {
    struct list_node head;
};

#define LIST_INIT(name) { { &(name).head, &(name).head } }
#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

void list_init(struct list *list);
bool list_empty(const struct list *list);
void list_push_back(struct list *list, struct list_node *node);
void list_push_front(struct list *list, struct list_node *node);
struct list_node *list_pop_front(struct list *list);   /* NULL when empty */
void list_remove(struct list_node *node);

#endif
