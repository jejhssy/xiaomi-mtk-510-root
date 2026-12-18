#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <linux/input.h>

static int fd, kfd;
static FILE *logf;

static void ev_fd(int target, int type, int code, int value)
{
    struct input_event e;
    memset(&e, 0, sizeof e);
    gettimeofday(&e.time, NULL);
    e.type = type; e.code = code; e.value = value;
    if (write(target, &e, sizeof e) < 0) { }
}

static void msleep(int ms)
{
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

static void touch_down(int x, int y)
{
    ev_fd(fd, EV_ABS, ABS_MT_SLOT, 0);
    ev_fd(fd, EV_ABS, ABS_MT_TRACKING_ID, 1);
    ev_fd(fd, EV_KEY, BTN_TOUCH, 1);
    ev_fd(fd, EV_ABS, ABS_MT_POSITION_X, x);
    ev_fd(fd, EV_ABS, ABS_MT_POSITION_Y, y);
    ev_fd(fd, EV_SYN, SYN_REPORT, 0);
}

static void touch_move(int x, int y)
{
    ev_fd(fd, EV_ABS, ABS_MT_POSITION_X, x);
    ev_fd(fd, EV_ABS, ABS_MT_POSITION_Y, y);
    ev_fd(fd, EV_SYN, SYN_REPORT, 0);
}

static void touch_up(void)
{
    ev_fd(fd, EV_ABS, ABS_MT_TRACKING_ID, -1);
    ev_fd(fd, EV_KEY, BTN_TOUCH, 0);
    ev_fd(fd, EV_SYN, SYN_REPORT, 0);
}

static long read_seq(const char *path, char *buf, size_t n)
{
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    size_t got = fread(buf, 1, n - 1, f);
    fclose(f);
    buf[got] = 0;
    char *end;
    long v = strtol(buf, &end, 10);
    if (end == buf) return -1;
    return v;
}

int main(int argc, char **argv)
{
    const char *dev = argc > 1 ? argv[1] : "/dev/input/event6";
    const char *cmdfile = "/data/local/tmp/.tapcmd";
    const int scale = 10;
    long last = -1;
    char buf[4096];

    fd = open(dev, O_RDWR);
    if (fd < 0) { perror("open input"); return 1; }
    kfd = open("/dev/input/event0", O_RDWR);
    if (kfd < 0) perror("open keys");

    logf = fopen("/data/local/tmp/tapd.log", "a");
    if (logf) { fprintf(logf, "tapd up fd=%d kfd=%d\n", fd, kfd); fflush(logf); }

    for (;;) {
        msleep(120);
        long seq = read_seq(cmdfile, buf, sizeof buf);
        if (seq < 0 || seq == last) continue;
        last = seq;

        char rest[4096];
        char *save = NULL;
        char *nl = strchr(buf, '\n');
        char *line = NULL;

        if (!nl) continue;
        snprintf(rest, sizeof rest, "%s", nl + 1);

        for (line = strtok_r(rest, "\n", &save); line;
             line = strtok_r(NULL, "\n", &save)) {
            int x, y, x2, y2, ms;
            if (sscanf(line, "tap %d %d", &x, &y) == 2) {
                touch_down(x * scale, y * scale); msleep(45);
                touch_up(); msleep(60);
                if (logf) { fprintf(logf, "tap %d %d\n", x, y); fflush(logf); }
            } else if (sscanf(line, "swipe %d %d %d %d %d", &x, &y, &x2, &y2, &ms) == 5) {
                if (ms <= 0) ms = 300;
                touch_down(x * scale, y * scale);
                for (int i = 1; i <= 12; i++) {
                    touch_move((x + (x2 - x) * i / 12) * scale,
                               (y + (y2 - y) * i / 12) * scale);
                    msleep(ms / 12);
                }
                touch_up(); msleep(60);
                if (logf) { fprintf(logf, "swipe %d %d %d %d\n", x, y, x2, y2); fflush(logf); }
            } else if (sscanf(line, "key %d", &x) == 1) {
                ev_fd(kfd, EV_KEY, x, 1); ev_fd(kfd, EV_SYN, SYN_REPORT, 0); msleep(40);
                ev_fd(kfd, EV_KEY, x, 0); ev_fd(kfd, EV_SYN, SYN_REPORT, 0);
                if (logf) { fprintf(logf, "key %d\n", x); fflush(logf); }
            }
        }
    }
}
