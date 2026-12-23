/* Intrusive circular doubly linked list [supplied]. See <util/list.h>. */
#include <util/list.h>

void list_init(struct list *list) {
    list->head.prev = &list->head;
    list->head.next = &list->head;
}

bool list_empty(const struct list *list) {
    return list->head.next == &list->head;
}

void list_push_back(struct list *list, struct list_node *node) {
    struct list_node *tail = list->head.prev;
    node->prev = tail;
    node->next = &list->head;
    tail->next = node;
    list->head.prev = node;
}

void list_push_front(struct list *list, struct list_node *node) {
    struct list_node *first = list->head.next;
    node->prev = &list->head;
    node->next = first;
    first->prev = node;
    list->head.next = node;
}

struct list_node *list_pop_front(struct list *list) {
    if (list_empty(list)) {
        return NULL;
    }
    struct list_node *node = list->head.next;
    list_remove(node);
    return node;
}

void list_remove(struct list_node *node) {
    node->prev->next = node->next;
    node->next->prev = node->prev;
    node->prev = NULL;
    node->next = NULL;
}
