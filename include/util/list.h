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
 * list_node` field *directly inside* your own struct. The list itself
 * (`struct list`) holds a single sentinel node `head`:
 *   - Empty list:     head.next == &head  and  head.prev == &head
 *   - Non-empty list: head <-> node_1 <-> node_2 <-> ... <-> head
 * Because the list is circular around `head`, pushing and popping at either
 * end and removing any node are all O(1) with no NULL special cases.
 *
 * RECOVERING YOUR STRUCT WITH container_of()
 * ------------------------------------------
 * List operations take and return `struct list_node *`, pointing to the
 * embedded node field inside your struct. `container_of()` subtracts
 * `offsetof(type, member)` to recover the enclosing struct pointer:
 *
 * ```c run
 * struct item {
 *     int id;
 *     struct list_node queue_node;
 * };
 *
 * static void example(void) {
 *     static struct list ready_queue = LIST_INIT(ready_queue);
 *     struct item a = { .id = 1 };
 *     struct item b = { .id = 2 };
 *
 *     list_push_back(&ready_queue, &a.queue_node);
 *     list_push_back(&ready_queue, &b.queue_node);
 *
 *     struct list_node *node = list_pop_front(&ready_queue);
 *     struct item *first = container_of(node, struct item, queue_node);
 *     TEST_REQUIRE(first == &a && first->id == 1, 1);
 *
 *     node = list_pop_front(&ready_queue);
 *     struct item *second = container_of(node, struct item, queue_node);
 *     TEST_REQUIRE(second == &b && second->id == 2, 2);
 *     TEST_REQUIRE(list_empty(&ready_queue), 3);
 * }
 * ```
 *
 * SAFE ITERATION WHEN REMOVING NODES (e.g. waking sleepers in sched_tick)
 * -----------------------------------------------------------------------
 * list_remove(node) clears node->next to NULL, so save `next` *before*
 * removing:
 *
 * ```c run
 * struct sleeper {
 *     int wake_tick;
 *     struct list_node node;
 * };
 *
 * static void example(void) {
 *     struct list sleep_list;
 *     struct list ready_queue;
 *     list_init(&sleep_list);
 *     list_init(&ready_queue);
 *
 *     struct sleeper s1 = { .wake_tick = 5 };
 *     struct sleeper s2 = { .wake_tick = 10 };
 *     list_push_back(&sleep_list, &s1.node);
 *     list_push_back(&sleep_list, &s2.node);
 *
 *     struct list_node *cur = sleep_list.head.next;
 *     while (cur != &sleep_list.head) {
 *         struct list_node *next = cur->next;
 *         struct sleeper *s = container_of(cur, struct sleeper, node);
 *         if (s->wake_tick <= 5) {
 *             list_remove(cur);
 *             list_push_back(&ready_queue, &s->node);
 *         }
 *         cur = next;
 *     }
 *
 *     struct list_node *woken = list_pop_front(&ready_queue);
 *     TEST_REQUIRE(container_of(woken, struct sleeper, node) == &s1, 1);
 *     TEST_REQUIRE(list_empty(&ready_queue) && !list_empty(&sleep_list), 2);
 * }
 * ```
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
