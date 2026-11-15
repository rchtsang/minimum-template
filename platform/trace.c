/* TRACE device [supplied]. See <platform/trace.h>. */
#include <platform/trace.h>

void trace_event(uint32_t value) {
    TRACE->event = value;
}
