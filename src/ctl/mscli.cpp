#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cstdio>
#include <cstring>
#include <string>

constexpr const char* kSocketPath = "/tmp/minislurm.sock";

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: mscli <command>\n"); return 2; }

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) { perror("socket"); return 1; }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, kSocketPath, sizeof(addr.sun_path) - 1);
    if (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("connect");
        return 1;
    }

    std::string msg = std::string(argv[1]) + "\n";
    (void)write(fd, msg.data(), msg.size());

    char buf[256];
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    if (n > 0) {
        buf[n] = '\0';
        std::fputs(buf, stdout);
    }
    close(fd);
    return 0;
}