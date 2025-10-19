#include <cstdlib>
#include <iostream>
#include <string>
#include <unistd.h>
#include <unused.hpp>  // TODO: remove before flight.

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

        execlp("cc", "cc", "-std=c11", "-pedantic",
               "-Werror=implicit-function-declaration", "-fsyntax-only", "-xc",
               "-", (char*)nullptr);
        _exit(127);
    }
    close(in[0]);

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
