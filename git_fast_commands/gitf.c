/*
 Atention: for Linux only!!!
    fast git comands for easy adding, commiting, pushing, changing branches and more

 for easyer use add ot PATH an bin 

 Build: cosmocc -O2 -o gitf gitf.c

 Usage:
    ./gitf                                                    ensure: init if needed, initial commit or ' ', push
    ./gitf -push                                              adds all diffs commits whit mesege ' ' and pushes in remoute branch
    ./gitf -r "URL"                                           git init + set origin <URL> (non-interactive)
    ./gitf remote                                             shows remotes, detects host, prompts if no origin
    ./gitf -v | -version | --version                          shows version
    ./gitf -p                                                 pulls from remoute branch
    ./gitf -b                                                 shows current branch
    ./gitf -b "branch_name"                                   changes to branch <branch_name>
    ./gitf -b "branch_name" -cr                               creates new branch <branch_name> and changes to it whit messege "initial commit"
    ./gitf -b "branch_name" -c -m "mesege_for_branch"         creates new branch <branch_name> and changes to it whit messege "mesege_for_branch"
    ./gitf -upv                                               returns to the previous version/(of the current branch)
    ./gitf -upv "commit_hash"                                 returns to the previous version/(of the current branch) with commit hash "commit_hash"
    ./gitf -upv "commit_hash" -m "mesege_for_branch"          returns to the previous version/(of the current branch) with commit hash "commit_hash" and adds a messege for the commit "mesege_for_branch"
    ./gitf -c                                                 checks all remout diffs
    ./gitf -c -p                                              checks all remout diffs and pulls them
    ./gitf -c -b "some_branch"                                checks all remout diffs for the branch "some_branch"
    ./gitf -c -b "some_branch" -p                             checks all remout diffs for the branch "some_branch" and pulls them
    ./gitf -c -b "some_branch" -p -m "mesege_for_branch"      checks all remout diffs for the branch "some_branch" and pulls them and adds a messege for the commit "mesege_for_branch"
    ./gitf -m "msg"                                           ensure with custom commit message
    ./gitf -push ["msg"]                                      adds all diffs commits whit mesege ' ' (or msg) and pushes
    ./gitf -push -m "msg"                                     same, flag form
    ./gitf -h | --help                                        shows help
*/
/*
    VERSION == 1
    {
        v1 gitf (ensure: init if needed, initial commit if no commits, ' ' otherwise, push)
        v1 gitf -push (adds all diffs commits whit mesege ' ' and pushes in remoute branch)
        v1 gitf -r "URL" (git init + set origin URL, non-interactive)
        v1 gitf remote (shows remotes, detects host, prompts if no origin)
        v1 gitf -v | -version | --version (shows version)
        v1 gitf -p (pulls from remoute branch)
        v1 gitf -b (shows current branch)
        v1 gitf -b "branch_name" (changes to branch <branch_name>)
        v1 gitf -b "branch_name" -cr (creates new branch <branch_name> and changes to it whit messege "initial commit")
        v1 gitf -b "branch_name" -cr -m "mesege_for_branch"(creates new branch <branch_name> and changes to it whit messege "mesege_for_branch")
        v1 gitf -upv returns to the previous version/(of the current branch)
        v1 gitf -upv "commit_hash" returns to the previous version/(of the current branch) with commit hash "commit_hash"
        v1 gitf -upv "commit_hash" -m "mesege_for_branch" returns to the previous version/(of the current branch) with commit hash "commit_hash" and adds a messege for the commit "mesege_for_branch"
        v1 gitf -c checks all remout diffs
        v1 gitf -c -p checks all remout diffs and pulls them
        v1 gitf -c -b "some_branch" checks all remout diffs for the branch "some_branch"
        v1 gitf -c -b "some_branch" -p checks all remout diffs for the branch "some_branch" and pulls them
        v1 gitf -c -b "some_branch" -p -m "mesege_for_branch" checks all remout diffs for the branch "some_branch" and pulls them and adds a messege for the commit "mesege_for_branch"
        v1 gitf -m "msg" (ensure with custom commit message)
        v1 gitf -push ["msg"] / -push -m "msg" (custom commit message for push)
        v1 gitf -h | --help shows help
    }
*/

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define GITF_VERSION "1"

/* ---------- helpers ---------- */

static int run(const char *cmd) {
    printf("$ %s\n", cmd);
    fflush(stdout);
    int rc = system(cmd);
    if (rc == -1) { perror("system"); return -1; }
    if (!WIFEXITED(rc)) return -1;
    return WEXITSTATUS(rc);
}
static int run_ok(const char *cmd) { return run(cmd) == 0; }
static void run_or_die(const char *cmd) {
    if (!run_ok(cmd)) { fprintf(stderr, "gitf: command failed: %s\n", cmd); exit(1); }
}

static int capture(const char *cmd, char *buf, size_t buflen) {
    FILE *p = popen(cmd, "r");
    if (!p) { perror("popen"); return -1; }
    size_t n = fread(buf, 1, buflen - 1, p);
    buf[n] = 0;
    while (n && (buf[n-1] == '\n' || buf[n-1] == '\r')) buf[--n] = 0;
    return pclose(p);
}

static char *shell_quote(const char *value) {
    size_t len = strlen(value);
    if (len > (SIZE_MAX - 3) / 4) return NULL;
    char *q = malloc(len * 4 + 3);
    if (!q) return NULL;
    char *o = q;
    *o++ = '\'';
    for (const char *p = value; *p; p++) {
        if (*p == '\'') { memcpy(o, "'\\''", 4); o += 4; }
        else            *o++ = *p;
    }
    *o++ = '\''; *o = 0;
    return q;
}

static int have_cmd(const char *name) {
    char cmd[128];
    snprintf(cmd, sizeof cmd, "command -v %s >/dev/null 2>&1", name);
    int rc = system(cmd);
    return rc != -1 && WIFEXITED(rc) && WEXITSTATUS(rc) == 0;
}

static int prompt_line(const char *label, char *buf, size_t buflen) {
    printf("%s", label);
    fflush(stdout);
    if (!fgets(buf, buflen, stdin)) return 0;
    size_t n = strlen(buf);
    while (n && (buf[n-1] == '\n' || buf[n-1] == '\r')) buf[--n] = 0;
    return 1;
}

/* Parse optional commit message from args starting at index `start`.
 * Accepts: `-m <msg>` (flag form) OR first non-flag arg (positional).
 * Returns NULL if none or if message is empty. */
static const char *parse_msg(int argc, char **argv, int start) {
    for (int i = start; i < argc; i++) {
        if (!strcmp(argv[i], "-m") && i + 1 < argc)
            return argv[i + 1][0] ? argv[i + 1] : NULL;
    }
    for (int i = start; i < argc; i++) {
        if (argv[i][0] != '-') return argv[i][0] ? argv[i] : NULL;
    }
    return NULL;
}

/* get tracking branch from `git status -sb`.
 * Avoids `@{u}` because cosmocc's popen() rejects `{`/`}`. */
static void get_tracking(char *out, size_t outlen) {
    out[0] = 0;
    char status[4096] = "";
    if (capture("git status -sb 2>/dev/null", status, sizeof status) != 0) return;
    if (strncmp(status, "## ", 3) != 0) return;
    char *p = status + 3;
    char *sep = strstr(p, "...");
    if (!sep) return;
    char *up = sep + 3;
    size_t i = 0;
    while (up[i] && up[i] != ' ' && up[i] != '\n' && i + 1 < outlen)
        out[i] = up[i], i++;
    out[i] = 0;
}

/* ---------- hosts ---------- */

typedef enum {
    HOST_NONE = 0,
    HOST_GITHUB,
    HOST_GITLAB,
    HOST_BITBUCKET,
    HOST_CODEBERG,
    HOST_CUSTOM,
} host_kind;

static const char *host_name(host_kind h) {
    switch (h) {
        case HOST_GITHUB:    return "GitHub";
        case HOST_GITLAB:    return "GitLab";
        case HOST_BITBUCKET: return "Bitbucket";
        case HOST_CODEBERG:  return "Codeberg";
        case HOST_CUSTOM:    return "custom";
        default:             return "unknown";
    }
}
static const char *host_domain(host_kind h) {
    switch (h) {
        case HOST_GITHUB:    return "github.com";
        case HOST_GITLAB:    return "gitlab.com";
        case HOST_BITBUCKET: return "bitbucket.org";
        case HOST_CODEBERG:  return "codeberg.org";
        default:             return NULL;
    }
}
static const char *host_cli(host_kind h) {
    switch (h) {
        case HOST_GITHUB:   return "gh";
        case HOST_GITLAB:   return "glab";
        case HOST_CODEBERG: return "tea";
        default:            return NULL;
    }
}
static const char *host_cli_hint(host_kind h) {
    switch (h) {
        case HOST_GITHUB:   return "https://cli.github.com/";
        case HOST_GITLAB:   return "https://gitlab.com/gitlab-org/cli";
        case HOST_CODEBERG: return "https://codeberg.org/forgejo-contrib/tea";
        default:            return "";
    }
}

static int extract_host(const char *url, char *host, size_t hostlen) {
    const char *start = NULL;
    if      (strncmp(url, "https://", 8) == 0) start = url + 8;
    else if (strncmp(url, "http://",  7) == 0) start = url + 7;
    else if (strncmp(url, "git://",   6) == 0) start = url + 6;
    else if (strncmp(url, "ssh://",   6) == 0) {
        const char *p = url + 6;
        const char *at = strchr(p, '@');
        start = at ? at + 1 : p;
    } else {
        const char *at = strchr(url, '@');
        if (!at) return -1;
        start = at + 1;
    }
    size_t i = 0;
    while (start[i] && start[i] != '/' && start[i] != ':' && i + 1 < hostlen)
        host[i] = start[i], i++;
    host[i] = 0;
    return i ? 0 : -1;
}

static host_kind detect_host(const char *url) {
    char host[256];
    if (extract_host(url, host, sizeof host) != 0) return HOST_NONE;
    #define ENDS(s) (strlen(host) >= strlen(s) && \
        strcmp(host + strlen(host) - strlen(s), s) == 0)
    if (ENDS("github.com"))    return HOST_GITHUB;
    if (ENDS("gitlab.com"))    return HOST_GITLAB;
    if (ENDS("bitbucket.org")) return HOST_BITBUCKET;
    if (ENDS("codeberg.org"))  return HOST_CODEBERG;
    if (strstr(host, "gitlab"))  return HOST_GITLAB;
    if (strstr(host, "github"))  return HOST_GITHUB;
    if (strstr(host, "gitea") || strstr(host, "forgejo") || strstr(host, "gogs"))
        return HOST_CODEBERG;
    return HOST_CUSTOM;
    #undef ENDS
}

/* ---------- ui ---------- */

static void banner(void) { puts("gitf " GITF_VERSION); }

static void help(void) {
    puts(
"Usage:\n"
"  gitf                                              ensure: init if needed, commit, push\n"
"  gitf -m <msg>                                     ensure with custom commit message\n"
"  gitf -r <URL>                                     git init + set origin <URL> (non-interactive)\n"
"  gitf remote                                       show remotes, detect host, prompt if no origin\n"
"  gitf -v | -version | --version                    show version\n"
"  gitf push [msg] | gitf -push [msg]                add all, commit ' ' (or msg), push\n"
"  gitf push -m <msg>                                same, git-style flag\n"
"  gitf -p                                           pull\n"
"  gitf -b                                           show current branch\n"
"  gitf -b <branch>                                  switch to <branch>\n"
"  gitf -b <branch> -cr | -c                         create branch (msg 'initial commit')\n"
"  gitf -b <branch> -cr | -c -m <msg>                create branch with <msg>\n"
"  gitf -upv                                         reset to previous commit\n"
"  gitf -upv <hash>                                  reset to <hash>\n"
"  gitf -upv <hash> -m <msg>                         reset to <hash>, then commit <msg>\n"
"  gitf -c                                           fetch & show remote diff\n"
"  gitf -c -p                                        fetch & pull\n"
"  gitf -c -b <branch>                               remote diff for <branch>\n"
"  gitf -c -b <branch> -p                            fetch & pull <branch>\n"
"  gitf -c -b <branch> -p -m <msg>                   fetch, pull, then commit <msg>\n"
"  gitf -h | --help                                  this help\n");
}

/* ---------- interactive setup ---------- */

static void interactive_setup(void) {
    printf("\nNo remote configured.\n\n");
    printf("Select host:\n");
    printf("  1) GitHub      github.com\n");
    printf("  2) GitLab      gitlab.com\n");
    printf("  3) Bitbucket   bitbucket.org\n");
    printf("  4) Codeberg    codeberg.org\n");
    printf("  5) Custom URL  (paste full remote)\n");
    printf("  6) Skip        (git init only, no remote)\n\n");

    char buf[1024];
    if (!prompt_line("Choice [1]: ", buf, sizeof buf)) return;
    int choice = atoi(buf);
    if (choice == 0) choice = 1;

    if (choice == 6) {
        printf("gitf: skipped — repo has no remote.\n");
        return;
    }

    if (choice == 5) {
        char url[1024];
        if (!prompt_line("Remote URL: ", url, sizeof url) || !url[0]) {
            printf("gitf: skipped.\n");
            return;
        }
        char *q = shell_quote(url);
        if (!q) { fprintf(stderr, "gitf: out of memory\n"); return; }
        char cmd[2048];
        snprintf(cmd, sizeof cmd, "git remote add origin %s", q);
        free(q);
        run_or_die(cmd);
        printf("gitf: origin -> %s\n", url);
        return;
    }

    if (choice < 1 || choice > 4) choice = 1;
    host_kind h = (choice == 1) ? HOST_GITHUB
                : (choice == 2) ? HOST_GITLAB
                : (choice == 3) ? HOST_BITBUCKET
                :                  HOST_CODEBERG;

    char def_user[256] = "";
    capture("git config user.name 2>/dev/null", def_user, sizeof def_user);

    char user[256] = "";
    char label[512];
    if (def_user[0]) snprintf(label, sizeof label, "Username [%s]: ", def_user);
    else             snprintf(label, sizeof label, "Username: ");
    if (!prompt_line(label, user, sizeof user)) return;
    if (!user[0]) {
        if (!def_user[0]) {
            fprintf(stderr, "gitf: username is required.\n");
            return;
        }
        snprintf(user, sizeof user, "%s", def_user);
    }

    char cwd[4096];
    if (!getcwd(cwd, sizeof cwd)) { perror("gitf: getcwd"); return; }
    char *folder = strrchr(cwd, '/');
    folder = folder ? folder + 1 : cwd;

    char name[256] = "";
    snprintf(label, sizeof label, "Name [%s]: ", folder);
    if (!prompt_line(label, name, sizeof name)) return;
    if (!name[0]) snprintf(name, sizeof name, "%s", folder);

    char url[1024];
    snprintf(url, sizeof url, "git@%s:%s/%s.git", host_domain(h), user, name);

    const char *cli = host_cli(h);
    int auto_created = 0;

    if (cli && have_cmd(cli)) {
        char yn[16];
        printf("gitf: '%s' installed — create repo on %s now? [Y/n]: ",
               cli, host_name(h));
        fflush(stdout);
        if (fgets(yn, sizeof yn, stdin) && yn[0] != 'n' && yn[0] != 'N') {
            char *quser = shell_quote(user);
            char *qname = shell_quote(name);
            char cmd[2048];
            cmd[0] = 0;
            if (quser && qname) {
                switch (h) {
                    case HOST_GITHUB:
                        snprintf(cmd, sizeof cmd,
                            "gh repo create %s/%s --source=. --remote=origin --push",
                            quser, qname);
                        break;
                    case HOST_GITLAB:
                        snprintf(cmd, sizeof cmd,
                            "glab repo create %s/%s --remote=origin --push",
                            quser, qname);
                        break;
                    case HOST_CODEBERG:
                        snprintf(cmd, sizeof cmd,
                            "tea repo create --name %s --owner %s --remote origin --push",
                            qname, quser);
                        break;
                    default: break;
                }
            }
            free(quser); free(qname);
            if (cmd[0] && run(cmd) == 0) auto_created = 1;
        }
    }

    if (!auto_created) {
        char *q = shell_quote(url);
        if (!q) { fprintf(stderr, "gitf: out of memory\n"); return; }
        char cmd[2048];
        char existing[512] = "";
        capture("git remote get-url origin 2>/dev/null", existing, sizeof existing);
        if (existing[0])
            snprintf(cmd, sizeof cmd, "git remote set-url origin %s", q);
        else
            snprintf(cmd, sizeof cmd, "git remote add origin %s", q);
        free(q);
        if (run_ok(cmd))
            printf("gitf: origin -> %s\n", url);
        else {
            printf("gitf: failed to configure origin\n");
            return;
        }

        if (cli && !have_cmd(cli))
            printf("gitf: install '%s' for auto-create: %s\n",
                   cli, host_cli_hint(h));
        if (cli)
            printf("gitf: create the repo at https://%s/new, then 'gitf push'\n",
                   host_domain(h));
        else
            printf("gitf: create the repo on %s, then 'gitf push'\n",
                   host_domain(h));
    }
}

/* ---------- actions ---------- */

static void act_init(const char *remote_url) {
    run_or_die("git init -b main 2>/dev/null || git init");

    char existing[1024];
    if (capture("git remote get-url origin 2>/dev/null",
                existing, sizeof existing) == 0 && existing[0]) {
        if (remote_url) {
            char *q = shell_quote(remote_url);
            if (!q) { fprintf(stderr, "gitf: out of memory\n"); exit(1); }
            char cmd[2048];
            snprintf(cmd, sizeof cmd, "git remote set-url origin %s", q);
            free(q);
            run_or_die(cmd);
            printf("gitf: origin -> %s\n", remote_url);
        } else {
            printf("gitf: origin already exists: %s\n", existing);
        }
        return;
    }

    if (remote_url) {
        char *q = shell_quote(remote_url);
        if (!q) { fprintf(stderr, "gitf: out of memory\n"); exit(1); }
        char cmd[2048];
        snprintf(cmd, sizeof cmd, "git remote add origin %s", q);
        free(q);
        run_or_die(cmd);
        printf("gitf: origin -> %s\n", remote_url);
        return;
    }

    interactive_setup();
}

/* bare `gitf` — idempotent: ensure repo, commit, push */
static void act_ensure(const char *msg) {
    /* 1. init if needed */
    int had_repo = (system("git rev-parse --git-dir >/dev/null 2>&1") == 0);
    if (!had_repo) {
        printf("gitf: initializing repo\n");
        run_or_die("git init -b main 2>/dev/null || git init");
    }

    /* 2. commit (initial if first, else msg or ' ') */
    int has_commits = (system("git rev-parse HEAD >/dev/null 2>&1") == 0);
    if (!has_commits) {
        const char *cm = msg ? msg : "initial commit";
        if (msg) printf("gitf: initial commit (\"%s\")\n", msg);
        else     printf("gitf: initial commit\n");
        char *qm = shell_quote(cm);
        if (!qm) { fprintf(stderr, "gitf: out of memory\n"); exit(1); }
        run_or_die("git add -A");
        char cmd[2048];
        snprintf(cmd, sizeof cmd, "git commit --allow-empty -m %s", qm);
        free(qm);
        run_or_die(cmd);
    } else {
        const char *cm = msg ? msg : " ";
        char *qm = shell_quote(cm);
        if (!qm) { fprintf(stderr, "gitf: out of memory\n"); exit(1); }
        run_or_die("git add -A");
        char cmd[2048];
        snprintf(cmd, sizeof cmd, "git commit -m %s || true", qm);
        free(qm);
        run_or_die(cmd);
    }

    /* 3. ensure origin */
    char origin[1024] = "";
    capture("git remote get-url origin 2>/dev/null", origin, sizeof origin);
    if (!origin[0]) {
        interactive_setup();
        capture("git remote get-url origin 2>/dev/null", origin, sizeof origin);
        if (!origin[0]) {
            printf("gitf: no remote configured — committed locally only.\n");
            return;
        }
    }

    /* 4. push */
    char track[256];
    get_tracking(track, sizeof track);
    if (track[0]) {
        printf("gitf: pushing to %s\n", track);
        if (!run_ok("git push")) {
            fprintf(stderr, "gitf: push failed — check auth, network, repo existence\n");
            exit(1);
        }
    } else {
        printf("gitf: first push (setting upstream)\n");
        if (!run_ok("git push -u origin HEAD")) {
            fprintf(stderr, "gitf: push failed — check auth, network, repo existence\n");
            exit(1);
        }
    }

    printf("gitf: done.\n");
}

static void act_remote(void) {
    if (system("git rev-parse --git-dir >/dev/null 2>&1") != 0) {
        fprintf(stderr, "gitf: not a git repository\n");
        exit(1);
    }

    FILE *p = popen("git remote -v 2>/dev/null", "r");
    if (!p) { perror("popen"); exit(1); }
    char out[8192];
    size_t n = fread(out, 1, sizeof out - 1, p);
    out[n] = 0;
    pclose(p);

    if (!out[0]) {
        interactive_setup();
        return;
    }
    printf("%s", out);

    char origin[1024] = "";
    capture("git remote get-url origin 2>/dev/null", origin, sizeof origin);

    if (!origin[0]) {
        char names[1024] = "";
        capture("git remote 2>/dev/null", names, sizeof names);
        printf("\ngitf: no 'origin'. Available remotes: %s\n", names);
        char pick[128];
        if (!prompt_line("Which should be origin? (empty = cancel): ",
                         pick, sizeof pick) || !pick[0]) return;
        char *q = shell_quote(pick);
        if (!q) { fprintf(stderr, "gitf: out of memory\n"); return; }
        char cmd[512];
        snprintf(cmd, sizeof cmd, "git remote rename %s origin", q);
        free(q);
        run_or_die(cmd);
        printf("gitf: renamed '%s' -> origin\n", pick);
        capture("git remote get-url origin 2>/dev/null", origin, sizeof origin);
    }

    host_kind h = detect_host(origin);
    printf("\ngitf: origin -> %s\n", origin);
    printf("gitf: host -> %s\n", host_name(h));

    const char *cli = host_cli(h);
    if (cli) {
        if (have_cmd(cli)) printf("gitf: '%s' installed\n", cli);
        else printf("gitf: '%s' not installed (hint: %s)\n",
                    cli, host_cli_hint(h));
    }

    char track[256];
    get_tracking(track, sizeof track);
    if (track[0])
        printf("gitf: tracking: %s\n", track);
    else
        printf("gitf: no upstream (use 'git push -u origin <branch>')\n");
}

static void act_push(const char *msg) {
    run_or_die("git add -A");

    const char *cm = msg ? msg : " ";
    char *qm = shell_quote(cm);
    if (!qm) { fprintf(stderr, "gitf: out of memory\n"); exit(1); }
    char cmd[2048];
    snprintf(cmd, sizeof cmd, "git commit -m %s || true", qm);
    free(qm);
    run_or_die(cmd);

    /* use `-u` if first push, else plain push */
    char track[256];
    get_tracking(track, sizeof track);
    if (track[0]) run_or_die("git push");
    else          run_or_die("git push -u origin HEAD");
}

static void act_pull(void) { run_or_die("git pull"); }

static void act_show_branch(void) {
    char b[256];
    if (capture("git rev-parse --abbrev-ref HEAD 2>/dev/null", b, sizeof b) == 0 && b[0])
        printf("%s\n", b);
}

static void act_switch_or_create(int argc, char **argv) {
    const char *branch = argv[1];
    int create = 0;
    const char *msg = "initial commit";
    for (int i = 2; i < argc; i++) {
        if      (!strcmp(argv[i], "-cr") || !strcmp(argv[i], "-c")) create = 1;
        else if (!strcmp(argv[i], "-m") && i + 1 < argc)            msg = argv[++i];
    }
    char *qb = shell_quote(branch);
    if (!qb) { fprintf(stderr, "gitf: out of memory\n"); exit(1); }
    char cmd[2048];
    if (create) {
        snprintf(cmd, sizeof cmd, "git checkout -b %s", qb);
        run_or_die(cmd);
        run_or_die("git add -A");
        char *qm = shell_quote(msg);
        if (!qm) { free(qb); fprintf(stderr, "gitf: out of memory\n"); exit(1); }
        snprintf(cmd, sizeof cmd, "git commit -m %s || true", qm);
        free(qm);
        run_or_die(cmd);
        snprintf(cmd, sizeof cmd, "git push -u origin %s", qb);
        run_or_die(cmd);
    } else {
        snprintf(cmd, sizeof cmd, "git checkout %s", qb);
        run_or_die(cmd);
    }
    free(qb);
}

static void act_upv(int argc, char **argv) {
    const char *hash = NULL, *msg = NULL;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-m") && i + 1 < argc) msg = argv[++i];
        else                                         hash = argv[i];
    }
    char cmd[1024];
    if (hash) {
        char *qh = shell_quote(hash);
        if (!qh) { fprintf(stderr, "gitf: out of memory\n"); exit(1); }
        snprintf(cmd, sizeof cmd, "git reset --hard %s", qh);
        free(qh);
    } else snprintf(cmd, sizeof cmd, "git reset --hard HEAD~1");
    run_or_die(cmd);
    if (msg) {
        char *qm = shell_quote(msg);
        if (!qm) { fprintf(stderr, "gitf: out of memory\n"); exit(1); }
        snprintf(cmd, sizeof cmd, "git commit --allow-empty -m %s", qm);
        free(qm);
        run_or_die(cmd);
    }
}

static void act_check(int argc, char **argv) {
    const char *branch = NULL, *msg = NULL;
    int pull = 0;
    for (int i = 1; i < argc; i++) {
        if      (!strcmp(argv[i], "-b") && i + 1 < argc) branch = argv[++i];
        else if (!strcmp(argv[i], "-p"))                 pull   = 1;
        else if (!strcmp(argv[i], "-m") && i + 1 < argc) msg    = argv[++i];
    }
    run_or_die("git fetch --all --prune");
    char cmd[1024];
    if (branch) {
        char *qb = shell_quote(branch);
        if (!qb) { fprintf(stderr, "gitf: out of memory\n"); exit(1); }
        snprintf(cmd, sizeof cmd,
            "git log HEAD..origin/%s --oneline 2>/dev/null || true", qb);
        free(qb);
        run(cmd);
    } else {
        char track[256];
        get_tracking(track, sizeof track);
        if (track[0]) {
            char *qt = shell_quote(track);
            if (!qt) { fprintf(stderr, "gitf: out of memory\n"); exit(1); }
            snprintf(cmd, sizeof cmd,
                "git log HEAD..%s --oneline 2>/dev/null || true", qt);
            free(qt);
            run(cmd);
        } else {
            printf("gitf: no upstream — nothing to check.\n");
        }
    }
    if (pull) {
        if (branch) {
            char *qb = shell_quote(branch);
            if (!qb) { fprintf(stderr, "gitf: out of memory\n"); exit(1); }
            snprintf(cmd, sizeof cmd, "git pull origin %s", qb);
            free(qb);
        } else snprintf(cmd, sizeof cmd, "git pull");
        run_or_die(cmd);
    }
    if (msg) {
        run_or_die("git add -A");
        char *qm = shell_quote(msg);
        if (!qm) { fprintf(stderr, "gitf: out of memory\n"); exit(1); }
        snprintf(cmd, sizeof cmd, "git commit -m %s || true", qm);
        free(qm);
        run_or_die(cmd);
    }
}

/* ---------- main ---------- */
int main(int argc, char **argv) {
    if (argc < 2) { act_ensure(NULL); return 0; }

    const char *a = argv[1];

    /* bare `gitf -m "msg"` — ensure with message */
    if (!strcmp(a, "-m") && argc >= 3) {
        act_ensure(argv[2][0] ? argv[2] : NULL);
        return 0;
    }

    if (!strcmp(a, "-h") || !strcmp(a, "--help"))    { help();   return 0; }
    if (!strcmp(a, "-v") || !strcmp(a, "-version") ||
        !strcmp(a, "--version"))                     { banner(); return 0; }

    if (!strcmp(a, "-r")) {
        if (argc < 3) {
            fprintf(stderr, "gitf: -r needs a URL\n");
            return 1;
        }
        act_init(argv[2]);
        return 0;
    }

    if (!strcmp(a, "remote"))                        { act_remote(); return 0; }
    if (!strcmp(a, "push") || !strcmp(a, "-push"))   {
        act_push(parse_msg(argc, argv, 2));
        return 0;
    }
    if (!strcmp(a, "-p"))                            { act_pull();   return 0; }

    if (!strcmp(a, "-b")) {
        if (argc < 3) { act_show_branch();        return 0; }
        act_switch_or_create(argc - 1, argv + 1); return 0;
    }
    if (!strcmp(a, "-upv")) { act_upv(argc - 1, argv + 1); return 0; }
    if (!strcmp(a, "-c"))   { act_check(argc - 1, argv + 1); return 0; }

    fprintf(stderr, "gitf: unknown argument: %s\n", a);
    help();
    return 1;
}