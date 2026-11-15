/*
 * Selftest: bytes received while the kernel is busy are buffered by the UART0
 * interrupt handler and returned by console_getc() in arrival order.
 */
#include <kernel/console.h>
#include <kernel/selftest.h>

void selftest(void) {
    /* The manifest sends "abc" at tick 0; spin so it arrives while we are busy. */
    for (volatile int delay = 0; delay < 20000; ++delay) {
    }
    TEST_REQUIRE(console_getc() == 'a', 0x1);
    TEST_REQUIRE(console_getc() == 'b', 0x2);
    TEST_REQUIRE(console_getc() == 'c', 0x3);
    TEST_PASS(0x102);
}
