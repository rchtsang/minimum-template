/*
 * POSIX-style process wait status encoding shared by kernel and user programs.
 * Since HW2.
 *
 * `waitpid(pid, &status, 0)` stores a packed wait-status word into `*status`:
 *   - Normal exit via exit(code) or returning from main():
 *       status = W_EXITCODE(code)   (bits 15..8 hold code & 0xff; bits 6..0 = 0)
 *       WIFEXITED(status) == true,  WEXITSTATUS(status) == (code & 0xff)
 *   - Terminated by a hardware fault / signal (e.g. SIGSEGV in HW5+):
 *       status = W_TERMSIGCODE(sig) (bits 6..0 hold sig & 0x7f, non-zero)
 *       WIFSIGNALED(status) == true, WTERMSIG(status) == (sig & 0x7f)
 *
 * ```c run
 * int normal = W_EXITCODE(7);
 * TEST_REQUIRE(WIFEXITED(normal) && !WIFSIGNALED(normal), 1);
 * TEST_REQUIRE(WEXITSTATUS(normal) == 7, 2);
 * TEST_REQUIRE(W_EXITCODE(0) == 0, 3);
 *
 * int faulted = W_TERMSIGCODE(SIGSEGV);
 * TEST_REQUIRE(WIFSIGNALED(faulted) && !WIFEXITED(faulted), 4);
 * TEST_REQUIRE(WTERMSIG(faulted) == SIGSEGV, 5);
 * ```
 */
#ifndef UAPI_WAIT_H
#define UAPI_WAIT_H

/* Signal numbers reported when a user process is killed by an unhandled fault. */
#define SIGILL  4
#define SIGSEGV 11

/* Decode a waitpid() status word (POSIX macros). */
#define WTERMSIG(status)    ((status) & 0x7f)
#define WEXITSTATUS(status) (((status) >> 8) & 0xff)
#define WIFEXITED(status)   (WTERMSIG(status) == 0)
#define WIFSIGNALED(status) (WTERMSIG(status) != 0)

/* Encode a waitpid() status word (used by kernel exit/fault paths). */
#define W_EXITCODE(code)    (((code) & 0xff) << 8)
#define W_TERMSIGCODE(sig)  ((sig) & 0x7f)

#endif
