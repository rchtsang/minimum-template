#ifndef PLATFORM_TRAP_H
#define PLATFORM_TRAP_H

#include <stddef.h>
#include <stdint.h>

#define TRAP_UNDEFINED (-4)
#define TRAP_SVC (-3)
#define TRAP_PREFETCH_ABORT (-2)
#define TRAP_DATA_ABORT (-1)

struct trap_frame {
    uint32_t r[13];
    uint32_t return_lr;
    uint32_t spsr;
    int32_t exception_id;
    uint32_t fault_pc;
    uint32_t dfsr;
    uint32_t dfar;
    uint32_t user_sp;
    uint32_t user_lr;
    uint32_t reserved;
};

_Static_assert(sizeof(struct trap_frame) == 88, "trap-frame size");
_Static_assert(_Alignof(struct trap_frame) == 4, "trap-frame alignment");
_Static_assert(offsetof(struct trap_frame, return_lr) == 52, "trap-frame lr offset");
_Static_assert(offsetof(struct trap_frame, spsr) == 56, "trap-frame spsr offset");
_Static_assert(offsetof(struct trap_frame, exception_id) == 60, "trap-frame id offset");
_Static_assert(offsetof(struct trap_frame, fault_pc) == 64, "trap-frame pc offset");
_Static_assert(offsetof(struct trap_frame, user_sp) == 76, "trap-frame user sp offset");

/* [supplied] Reports an unexpected exception on UART0 and halts. */
void platform_exception(const struct trap_frame *frame) __attribute__((noreturn));

/*
 * [supplied] Restores registers (including banked user SP/LR) and returns from
 * an exception (or enters user mode for the first time) via rfeia from `frame`.
 */
void trap_return(struct trap_frame *frame) __attribute__((noreturn));

/*
 * [student from HW5/HW6; weak defaults panic via platform_exception()]
 * Called on the faulting task's SVC kernel stack with IRQs masked. Returning
 * resumes the trapped context through trap_return().
 */
void svc_handler(struct trap_frame *frame);
void abort_handler(struct trap_frame *frame);

#endif
