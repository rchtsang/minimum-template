/*
 * User module: tests nested mkdir, chdir, relative paths, "." and "..",
 * getcwd, directory read() (struct dirent), rmdir (-ENOTEMPTY), and cwd
 * inheritance across fork().
 */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <kernel/program.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <util/string.h>

static int fs_dirs_main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    char cwd[64];
    if (getcwd(cwd, sizeof cwd) != 1 || strcmp(cwd, "/") != 0) {
        return 1;
    }

    if (mkdir("/a", 0) != 0 || mkdir("/a/b", 0) != 0) {
        return 2;
    }
    if (mkdir("/a", 0) != -EEXIST) {
        return 3;
    }

    if (chdir("/a/b") != 0) {
        return 4;
    }
    if (getcwd(cwd, sizeof cwd) != 4 || strcmp(cwd, "/a/b") != 0) {
        return 5;
    }

    /* Relative file creation inside /a/b. */
    int fd = open("item.txt", O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0 || write(fd, "ok", 2) != 2) {
        return 6;
    }
    close(fd);

    /* Non-empty rmdir must fail with -ENOTEMPTY. */
    if (rmdir("/a/b") != -ENOTEMPTY) {
        return 7;
    }

    /* Forked child inherits /a/b cwd and can access item.txt via relative path. */
    pid_t child = fork();
    if (child < 0) {
        return 8;
    }
    if (child == 0) {
        char ccwd[64];
        if (getcwd(ccwd, sizeof ccwd) != 4 || strcmp(ccwd, "/a/b") != 0) {
            return 1;
        }
        int cfd = open("./item.txt", O_RDONLY);
        char b[4];
        if (cfd < 0 || read(cfd, b, 2) != 2 || memcmp(b, "ok", 2) != 0) {
            return 2;
        }
        close(cfd);
        return 0;
    }
    int st = -1;
    if (waitpid(child, &st, 0) != child || !WIFEXITED(st) || WEXITSTATUS(st) != 0) {
        return 9;
    }

    /* Read directory entries via open() + read(struct dirent). */
    int dfd = open(".", O_RDONLY);
    if (dfd < 0) {
        return 10;
    }
    int saw_dot = 0, saw_dotdot = 0, saw_item = 0;
    struct dirent de;
    while (read(dfd, &de, sizeof de) == (ssize_t)sizeof de) {
        if (de.d_ino == 0u) {
            return 11; /* unused slots must be skipped */
        }
        if (strcmp(de.d_name, ".") == 0) {
            saw_dot = 1;
        } else if (strcmp(de.d_name, "..") == 0) {
            saw_dotdot = 1;
        } else if (strcmp(de.d_name, "item.txt") == 0) {
            saw_item = 1;
        }
    }
    close(dfd);
    if (!saw_dot || !saw_dotdot || !saw_item) {
        return 12;
    }

    /* Navigate back with "..", unlink item, and rmdir cleanly. */
    if (unlink("item.txt") != 0) {
        return 13;
    }
    if (chdir("..") != 0 || getcwd(cwd, sizeof cwd) != 2 || strcmp(cwd, "/a") != 0) {
        return 14;
    }
    if (rmdir("b") != 0) {
        return 15;
    }
    if (chdir("..") != 0 || getcwd(cwd, sizeof cwd) != 1 || strcmp(cwd, "/") != 0) {
        return 16;
    }
    if (rmdir("/a") != 0) {
        return 17;
    }

    return 0;
}

PROGRAM(fs_dirs, fs_dirs_main);
