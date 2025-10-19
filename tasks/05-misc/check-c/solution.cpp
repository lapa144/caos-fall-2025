#include <cstdlib>
#include <iostream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cout << "Invalid\n";
        return -1;
    }
    const std::string body = argv[1];
    const std::string prolog = "void f(void){\n";
    const std::string epilog = "\n}\n";

    int in[2];
    if (pipe(in) < 0) {
        return -1;
    }
    pid_t pid = fork();
    if (pid < 0) {
        close(in[0]);
        close(in[1]);
        return -1;
    }
    if (pid == 0) {
        dup2(in[0], STDIN_FILENO);
        close(in[0]);
        close(in[1]);
        execlp("cc", "cc",
               "-std=c11",
               "-pedantic",
               "-Werror=implicit-function-declaration",
               "-fsyntax-only",
               "-x", "c",
               "-",
               (char*)nullptr);
        _exit(127);
    }
    close(in[0]);
    (void)!write(in[1], prolog.data(), prolog.size());
    (void)!write(in[1], body.data(),   body.size());
    (void)!write(in[1], epilog.data(), epilog.size());
    close(in[1]);

    int st = 0;
    if (waitpid(pid, &st, 0) < 0) {
        std::cout << "Invalid\n";
        return 0;
    }

    if (WIFEXITED(st) && WEXITSTATUS(st) == 0) {
        std::cout << "Valid\n";
    } else {
        std::cout << "Invalid\n";
    }
    return 0;
}
