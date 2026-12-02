#include <unistd.h>
#include <sys/wait.h>
#include <cstdio>

int main() {
    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        char* args[] = {(char*)"ls", (char*)"/nonexistent", nullptr};
        execvp("ls", args);
        perror("execvp");
        return 1;
    }

    int status;
    waitpid(pid, &status, 0);

    if (WIFEXITED(status)) {
        printf("child exited with code %d\n", WEXITSTATUS(status));
    }
    return 0;
}