/* Kernel thread contexts [supplied]. See <kernel/context.h>; the switch is context.S. */
#include <kernel/context.h>

void context_start(void);

void context_init(struct context *ctx, void *stack_top, void (*entry)(void *),
                  void *arg, void (*on_return)(void)) {
    for (unsigned i = 0; i < 8; ++i) {
        ctx->r4_r11[i] = 0;
    }
    ctx->r4_r11[0] = (uint32_t)(uintptr_t)entry;
    ctx->r4_r11[1] = (uint32_t)(uintptr_t)arg;
    ctx->r4_r11[2] = (uint32_t)(uintptr_t)on_return;
    ctx->sp = (uint32_t)(uintptr_t)stack_top & ~UINT32_C(7);
    ctx->lr = (uint32_t)(uintptr_t)context_start;
    ctx->user_sp = 0;
    ctx->user_lr = 0;
}
