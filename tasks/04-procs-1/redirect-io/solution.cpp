#include <sys/wait.h>
#include <unistd.h>
#include <unused.hpp>  // TODO: remove before flight.

int main(int argc, char** argv) {
    if (argc != 4) {
        return -1;
    }
    auto CMD = argv[1];

    int fd_in = open(argv[2], O_RDONLY);
    if (fd_in == -1) {
        return -1;
    }

    int fd_out = open(argv[3]), O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd_out == -1) {
        return -1;
    }

    pid_t pid = fork();

    if (pid == -1) {
        return -1;
    }

    if (pid == 0) {
        if (dup2(fd_in, STDIN_FILENO) < 0) {
            return -1;
        }
        if (dup2(fd_out, STDOUT_FILENO) < 0) {
            return -1;
        }

        close(fd_out);
        close(fd_in);

        execlp(CMD, CMD, NULL);
    } else {
        close(fd_out);
        close(fd_in);

        waitpid(pid, NULL, 0);
    }
    return 0;
}
