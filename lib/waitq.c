/* Wait queue initialization [supplied]. See <kernel/sched.h>. */
#include <kernel/sched.h>

void waitq_init(struct waitq *waitq) {
    list_init(&waitq->waiters);
}
