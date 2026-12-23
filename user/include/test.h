/* Program-side test reporting via SYS_TRACE (never touches MMIO). Since HW2. */
#ifndef USER_TEST_H
#define USER_TEST_H

#include <stdint.h>
#include <unistd.h>

#define USER_TEST_PASS(code) trace(UINT32_C(0x20000000) | ((code) & 0x0fffffffu))
#define USER_TEST_FAIL(code) trace(UINT32_C(0xf0000000) | ((code) & 0x0fffffffu))
#define USER_TEST_REQUIRE(condition, code) \
    do { if (!(condition)) { USER_TEST_FAIL(code); } } while (0)

#endif
