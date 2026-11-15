/* Test hooks. Since HW1. */
#ifndef KERNEL_SELFTEST_H
#define KERNEL_SELFTEST_H

#include <stdint.h>

#include <platform/trace.h>

/*
 * [supplied no-op; tests replace it] kernel_main must call this exactly once,
 * after console_init() and irq_enable_cpu() and before starting the shell.
 * Test builds link a test-owned definition that exercises the kernel through
 * its declared interfaces and reports with TEST_PASS/TEST_FAIL.
 */
void selftest(void);

/* Report a test result through the TRACE device. */
#define TEST_PASS(code) minemu_trace_event(UINT32_C(0x20000000) | ((code) & 0x0fffffffu))
#define TEST_FAIL(code) minemu_trace_event(UINT32_C(0xf0000000) | ((code) & 0x0fffffffu))
#define TEST_REQUIRE(condition, code) \
    do { if (!(condition)) { TEST_FAIL(code); } } while (0)

#endif
