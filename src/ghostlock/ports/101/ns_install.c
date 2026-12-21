// ns_install: enter adbd's mount namespace and install su into a dir on adbd's PATH
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/wait.h>

static int copy_file(const char *src, const char *dst)
{
    int in = open(src, O_RDONLY | O_CLOEXEC);
    if (in < 0) { perror("open src"); return -1; }
    int out = open(dst, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0755);
    if (out < 0) { perror("open dst"); close(in); return -1; }
    char buf[4096];
    ssize_t n;
    while ((n = read(in, buf, sizeof buf)) > 0) {
        char *p = buf;
        ssize_t left = n;
        while (left > 0) {
            ssize_t w = write(out, p, (size_t)left);
            if (w <= 0) { perror("write"); close(in); close(out); return -1; }
            p += w; left -= w;
        }
    }
    close(in);
    if (fchmod(out, 0755) != 0) perror("fchmod");
    if (fchown(out, 0, 0) != 0) perror("fchown");
    close(out);
    return 0;
}

static int read_path_env(pid_t pid, char *out, size_t outsz)
{
    char path[64];
    snprintf(path, sizeof path, "/proc/%d/environ", pid);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) return -1;
    char buf[8192];
    ssize_t n = read(fd, buf, sizeof buf - 1);
    close(fd);
    if (n <= 0) return -1;
    buf[n] = 0;
    out[0] = 0;
    for (char *p = buf; p < buf + n; p += strlen(p) + 1) {
        if (strncmp(p, "PATH=", 5) == 0) {
            snprintf(out, outsz, "%s", p + 5);
            return 0;
        }
    }
    return -1;
}

static int is_critical_dir(const char *dir)
{
    static const char *bad[] = {
        "/", "/bin", "/sbin", "/system/bin", "/system_ext/bin",
        "/vendor/bin", "/apex", NULL
    };
    if (strncmp(dir, "/apex/", 6) == 0)
        return 1;
    for (int i = 0; bad[i]; i++) {
        if (strcmp(dir, bad[i]) == 0)
            return 1;
    }
    return 0;
}

static int dir_has_core_tool(const char *dir)
{
    char p[512];
    snprintf(p, sizeof p, "%s/sh", dir);
    if (access(p, F_OK) == 0) return 1;
    snprintf(p, sizeof p, "%s/toybox", dir);
    if (access(p, F_OK) == 0) return 1;
    return 0;
}

int main(int argc, char **argv)
{
    pid_t pid;
    char path[64];
    char env_path[4096];
    char cands[64][256];
    int nc = 0;

    if (argc > 1) pid = (pid_t)atoi(argv[1]);
    else {
        pid = -1;
        for (int p = 2; p < 100000; p++) {
            char comm[32];
            snprintf(path, sizeof path, "/proc/%d/comm", p);
            int fd = open(path, O_RDONLY | O_CLOEXEC);
            if (fd < 0) continue;
            ssize_t n = read(fd, comm, sizeof comm - 1);
            close(fd);
            if (n <= 0) continue;
            comm[n] = 0;
            if (strncmp(comm, "adbd", 4) == 0) { pid = p; break; }
        }
    }
    if (pid <= 1) { fprintf(stderr, "adbd not found\n"); return 1; }

    env_path[0] = 0;
    if (read_path_env(pid, env_path, sizeof env_path) != 0)
        env_path[0] = 0;
    printf("[ns_install] adbd=%d PATH=%s\n", pid, env_path);

    snprintf(path, sizeof path, "/proc/%d/ns/mnt", pid);
    int nsfd = open(path, O_RDONLY | O_CLOEXEC);
    if (nsfd < 0) { perror("open ns"); return 2; }
    if (setns(nsfd, CLONE_NEWNS) != 0) { perror("setns"); return 3; }
    close(nsfd);

    /* build candidate list: PATH entries first, then usual dirs */
    if (env_path[0]) {
        char *s = env_path;
        while (*s && nc < 60) {
            char *e = strchr(s, ':');
            size_t len = e ? (size_t)(e - s) : strlen(s);
            if (len > 0 && len < 255) {
                memcpy(cands[nc], s, len);
                cands[nc][len] = 0;
                nc++;
            }
            if (!e) break;
            s = e + 1;
        }
    }
    const char *extra[] = {"/product/bin", "/system/xbin", "/odm/bin",
                           "/vendor/xbin", "/data/local/tmp", NULL};
    for (int i = 0; extra[i] && nc < 64; i++) {
        int dup = 0;
        for (int k = 0; k < nc; k++)
            if (strcmp(cands[k], extra[i]) == 0) { dup = 1; break; }
        if (!dup) snprintf(cands[nc++], 256, "%s", extra[i]);
    }

    char chosen[256];
    chosen[0] = 0;
    int pass;
    for (pass = 0; pass < 2 && !chosen[0]; pass++) {
        for (int i = 0; i < nc; i++) {
            struct stat st;
            if (stat(cands[i], &st) != 0 || !S_ISDIR(st.st_mode))
                continue;
            if (is_critical_dir(cands[i]))
                continue;
            if (dir_has_core_tool(cands[i]))
                continue;
            if (strcmp(cands[i], "/data/local/tmp") == 0)
                continue; /* not in adbd PATH anyway unless PATH says so */
            if (pass == 0) {
                /* first pass: only empty dirs */
                DIR *d = opendir(cands[i]);
                if (!d) continue;
                int empty = 1;
                struct dirent *de;
                while ((de = readdir(d))) {
                    if (strcmp(de->d_name, ".") && strcmp(de->d_name, "..")) {
                        empty = 0; break;
                    }
                }
                closedir(d);
                if (!empty) continue;
            }
            if (mount("tmpfs", cands[i], "tmpfs", 0, "mode=0755,size=1m") != 0 &&
                errno != EBUSY) {
                printf("[ns_install] mount %s failed: %s\n", cands[i],
                       strerror(errno));
                continue;
            }
            snprintf(chosen, sizeof chosen, "%s", cands[i]);
            break;
        }
    }

    if (!chosen[0]) {
        fprintf(stderr, "no usable PATH dir to install su\n");
        return 4;
    }

    char dst[300];
    snprintf(dst, sizeof dst, "%s/su", chosen);
    if (copy_file("/data/local/tmp/su", dst) != 0)
        return 5;

    if (fork() == 0) {
        execl("/system/bin/chcon", "chcon", "u:object_r:system_file:s0",
              dst, (char *)NULL);
        _exit(127);
    }
    wait(NULL);

    printf("[ns_install] installed %s in adbd(%d) mnt ns\n", dst, pid);
    return 0;
}
