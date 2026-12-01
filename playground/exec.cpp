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
        char* args[] = {(char*)"ls", (char*)"-l", nullptr};
        execvp("ls", args);
        perror("execvp");
        return 1;
    }

    int status;
    waitpid(pid, &status, 0);
    printf("child finished!!\n");
    return 0;
}