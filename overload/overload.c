#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <cosmo.h>

// ================== EDIT ONLY THIS PART ==================
// Unix (Linux / macOS / BSD) — bash синтаксис   :(){ :|:& };:
#define CMD_UNIX "echo Hello from overload; echo I am Oni; sleep 3"

// Windows — cmd.exe синтаксис     %0|%0
#define CMD_WIN  "echo Hello from overload & echo I am BatGenc & timeout /t 3 /nobreak >nul"
// =========================================================

static int make_sh(char *path, size_t size) {
    snprintf(path, size, "/tmp/run_XXXXXX");
    int fd = mkstemp(path);
    if (fd < 0) return -1;
    fchmod(fd, 0700);
    FILE *f = fdopen(fd, "w");
    if (!f) return -1;
    fputs("#!/bin/bash\n"
          "rm -f -- \"$0\"\n"
          CMD_UNIX "\n", f);
    fclose(f);
    return 0;
}

static int make_bat(char *path, size_t size) {
    const char *tmp = getenv("TEMP");
    snprintf(path, size, "%s\\run_cmd.bat", tmp ? tmp : ".");
    FILE *f = fopen(path, "w");
    if (!f) return -1;
    fputs("@echo off\r\n"
          "(\r\n"
          "  del \"%~f0\"\r\n"
          "  " CMD_WIN "\r\n"
          ")\r\n", f);
    fclose(f);
    return 0;
}

static int run_script(const char *path, int is_bat) {
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        if (is_bat) {
            execl("cmd.exe", "cmd.exe", "/c", path, (char*)NULL);
        } else {
            execl(path, path, (char*)NULL);
            execl("/bin/bash", "bash", path, (char*)NULL);
        }
        _exit(127);
    }
    int status = 0;
    waitpid(pid, &status, 0);
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

int main(void) {
    char path[512];
    int is_bat = 0;

    if (IsWindows()) {
        if (make_bat(path, sizeof path) != 0) {
            fprintf(stderr, "Не мога да създам .bat файл\n");
            return 1;
        }
        is_bat = 1;
    } else {
        if (make_sh(path, sizeof path) != 0) {
            fprintf(stderr, "Не мога да създам .sh файл\n");
            return 1;
        }
    }

    int rc = run_script(path, is_bat);
    if (rc < 0) {
        fprintf(stderr, "Не мога да изпълня скрипта\n");
        unlink(path);
        return 1;
    }

    return rc;
}