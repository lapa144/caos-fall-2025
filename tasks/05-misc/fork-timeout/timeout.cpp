#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/wait.h>
#include <unistd.h>

static int usage() {
    std::fprintf(stderr, "usage: timeout duration command [args ...]\n");
    return 125;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        return usage();
    }

    errno = 0;
    char* end = nullptr;
    int duration = std::strtoll(argv[1], &end, 10);

    pid_t cmd = fork();

    if (cmd < 0) {
        return 125;
    }

    if (cmd == 0) {
        setpgid(0, 0);
        execvp(argv[2], argv + 2);
        _exit(127);
    }

    pid_t tmr = fork();

    if (tmr < 0) {
        kill(-cmd, SIGKILL);
        waitpid(cmd, NULL, 0);
        return 125;
    }

    if (tmr == 0) {
        sleep(duration);
        _exit(0);
    }

    int st = 0;

    pid_t done = waitpid(-1, &st, 0);

    if (done < 0) {
        kill(-cmd, SIGKILL);
        waitpid(cmd, nullptr, 0);
        kill(tmr, SIGKILL);
        waitpid(tmr, nullptr, 0);
        return 125;
    }

    if (done == cmd) {
        kill(tmr, SIGTERM);
        waitpid(tmr, nullptr, 0);

        if (WIFEXITED(st)) {
            return WEXITSTATUS(st);
        }
        if (WIFSIGNALED(st)) {
            return 128 + WTERMSIG(st);
        }
        return 125;
    }
    kill(-cmd, SIGTERM);

    for (int i = 0; i < 3; ++i) {
        pid_t r = waitpid(cmd, &st, WNOHANG);
        if (r == cmd) {
            break;
        }
        sleep(1);
    }

    return 124;
}
