#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        return -1;
    }
    auto CMD_1 = argv[0];
    auto CMD_2 = argv[1];

    int fd[2];
    if (pipe(fd) == -1) {
        return -1;
    }

    pid_t pid_1 = fork();

    if (pid_1 == -1) {
        return -1;
    }
    if (pid_1 == 0) {
        close(fd[0]);
        if (dup2(fd[1], STDOUT_FILENO) == -1) {
            return -1;
        }
        close(fd[1]);
        execlp(CMD_1, CMD_1, NULL);
    }

    pid_t pid_2 = fork();
    if (pid_2 == -1) {
        return -1;
    }
    if (pid_2 == 0) {
        close(fd[1]);
        if (dup2(fd[0], STDIN_FILENO) == -1) {
            return -1;
        }
        close(fd[0]);
        execlp(CMD_2, CMD_2, NULL);
    }
    close(fd[0]);
    close(fd[1]);
    waitpid(pid_1, NULL, 0);
    waitpid(pid_2, NULL, 0);
    return 0;
}
