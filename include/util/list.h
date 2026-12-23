/*
 * Intrusive circular doubly linked list (Linux list_head style).
 * Since HW3. All functions [supplied] in lib/util/list.c.
 *
 * HOW AN INTRUSIVE LIST WORKS
 * ---------------------------
 * In an ordinary linked list, each node allocates memory and stores a `void *`
 * pointer to your data. In an OS kernel (especially before malloc exists!),
 * allocating a wrapper node just to put a task on a ready queue is slow and
 * can fail with out-of-memory.
 *
 * An intrusive list flips the relationship around: you embed a `struct
 * list_node` field *directly inside* your own struct:
 *
 *     struct task {
 *         int tid;
 *         ...
 *         struct list_node queue_node;   // links this task into ONE list
 *     };
 *
 * The list itself (`struct list`) holds a single sentinel node `head`:
 *   - Empty list:     head.next == &head  and  head.prev == &head
 *   - Non-empty list: head <-> node_1 <-> node_2 <-> ... <-> head
 * Because the list is circular around `head`, pushing and popping at either
 * end and removing any node are all O(1) with no NULL special cases.
 *
 * RECOVERING YOUR STRUCT WITH container_of()
 * ------------------------------------------
 * List operations take and return `struct list_node *`, pointing to the
 * embedded `queue_node` field inside your struct. `container_of()` subtracts
 * `offsetof(struct task, queue_node)` to recover the enclosing `struct task *`:
 *
 *     static struct list ready_queue = LIST_INIT(ready_queue);
 *
 *     // Enqueue a task at the tail:
 *     list_push_back(&ready_queue, &t->queue_node);
 *
 *     // Dequeue the front task:
 *     struct list_node *node = list_pop_front(&ready_queue);
 *     if (node != NULL) {
 *         struct task *t = container_of(node, struct task, queue_node);
 *         ...
 *     }
 *
 * SAFE ITERATION WHEN REMOVING NODES (e.g. waking sleepers in sched_tick)
 * -----------------------------------------------------------------------
 * list_remove(node) clears node->next to NULL, so save `next` *before*
 * removing:
 *
 *     struct list_node *node = sleep_list.head.next;
 *     while (node != &sleep_list.head) {
 *         struct list_node *next = node->next;
 *         struct task *t = container_of(node, struct task, queue_node);
 *         if (should_wake(t)) {
 *             list_remove(node);
 *             list_push_back(&ready_queue, &t->queue_node);
 *         }
 *         node = next;
 *     }
 *
 * IMPORTANT INVARIANT
 * -------------------
 * One `struct list_node` can belong to AT MOST ONE list at a time! If a task
 * is in `ready_queue`, it must be removed before putting that same `queue_node`
 * into `sleep_list` or a `struct waitq`.
 */
#ifndef UTIL_LIST_H
#define UTIL_LIST_H

#include <stdbool.h>
#include <stddef.h>

struct list_node {
    struct list_node *prev;
    struct list_node *next;
};

struct list {
    struct list_node head;   /* sentinel: head.next is front, head.prev is back */
};

/* Static initializer for a global/static list:
     static struct list my_list = LIST_INIT(my_list); */
#define LIST_INIT(name) { { &(name).head, &(name).head } }

/* Given `ptr` pointing to field `member` inside `type`, returns `(type *)`. */
#define container_of(ptr, type, member) \
    ((type *)((char *)(ptr) - offsetof(type, member)))

/* Runtime initializer for a stack- or struct-embedded list. */
void list_init(struct list *list);

/* Returns true iff `list` contains no elements. */
bool list_empty(const struct list *list);

/* Appends `node` to the tail (FIFO enqueue). `node` must not be in any list. */
void list_push_back(struct list *list, struct list_node *node);

/* Prepends `node` to the front. `node` must not be in any list. */
void list_push_front(struct list *list, struct list_node *node);

/* Removes and returns the front node (FIFO dequeue), or NULL if empty. */
struct list_node *list_pop_front(struct list *list);

/* Unlinks `node` from whichever list it is currently in (O(1)). */
void list_remove(struct list_node *node);

#endif
