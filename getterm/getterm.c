#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/utsname.h>
#include <cosmo.h>

#define CMD "echo Hello; exec bash"

// Стартира програма БЕЗ да чака. Връща 0 при успешен fork/exec, -1 при грешка.
static int spawn(char *const argv[]) {
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        execvp(argv[0], argv);
        _exit(127);
    }
    return 0;
}

static int exists(const char *path) {
    return access(path, X_OK) == 0;
}

// Стартира терминал с аргументи. Връща 1 при успех.
static int launch(const char *prog, char *const args[], int nargs) {
    if (!exists(prog)) return 0;
    printf("Използвам: %s\n", prog);
    char *argv[16];
    argv[0] = (char*)prog;
    for (int i = 0; i < nargs && i < 14; i++) argv[i+1] = args[i];
    argv[nargs+1] = NULL;
    return spawn(argv) == 0;
}

int main(void) {
    // ---- Само Unix: Linux / macOS / BSD ----
    if (IsWindows()) {
        fprintf(stderr, "This build is Unix-only.\n");
        return 1;
    }

    // Проверка на ядрото
    struct utsname u;
    if (uname(&u) == 0)
        printf("Kernel: %s %s\n", u.sysname, u.release);

    // macOS — Terminal.app през AppleScript
    if (IsXnu()) {
        printf("macOS: Terminal.app\n");
        char *a[] = {"-e", "tell application \"Terminal\" to activate",
                     "-e", "tell application \"Terminal\" to do script \"" CMD "\"", NULL};
        return launch("osascript", a, 4) ? 0 : 1;
    }

    // ---- Linux / BSD ----
    // 1. $TERMINAL
    const char *env_term = getenv("TERMINAL");
    if (env_term && exists(env_term)) {
        printf("Използвам $TERMINAL: %s\n", env_term);
        char *a[] = {"-e", "bash", "-c", CMD, NULL};
        return launch(env_term, a, 4) ? 0 : 1;
    }

    // 2. gnome-terminal директно (с --quiet, без --wait)
    {
        char *a[] = {"--quiet", "--", "bash", "-c", CMD, NULL};
        if (launch("/usr/bin/gnome-terminal", a, 5)) return 0;
    }

    // 3. xdg-terminal-exec (freedesktop стандарт)
    {
        char *a[] = {"bash", "-c", CMD, NULL};
        if (launch("/usr/bin/xdg-terminal-exec", a, 3)) return 0;
    }

    // 4. konsole
    {
        char *a[] = {"-e", "bash", "-c", CMD, NULL};
        if (launch("/usr/bin/konsole", a, 4)) return 0;
    }

    // 5. xfce4-terminal
    {
        char *a[] = {"-x", "bash", "-c", CMD, NULL};
        if (launch("/usr/bin/xfce4-terminal", a, 4)) return 0;
    }

    // 6. xterm
    {
        char *a[] = {"-e", "bash", "-c", CMD, NULL};
        if (launch("/usr/bin/xterm", a, 4)) return 0;
    }

    // 7. x-terminal-emulator (последна мярка)
    {
        char *a[] = {"-e", "bash", "-c", CMD, NULL};
        if (launch("/usr/bin/x-terminal-emulator", a, 4)) return 0;
    }

    fprintf(stderr, "Не е намерен терминал.\n");
    return 1;
}