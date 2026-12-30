#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cstdio>
#include <cstring>
#include <string>

constexpr const char* kSocketPath = "/tmp/minislurm.sock";

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: mscli <command> [args...]\n"); return 2; }

    std::string msg;
    for (int i = 1; i < argc; ++i) {
        if (i > 1) msg += ' ';
        msg += argv[i];
    }
    msg += '\n';

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) { perror("socket"); return 1; }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, kSocketPath, sizeof(addr.sun_path) - 1);
    if (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("connect");
        return 1;
    }

    (void)write(fd, msg.data(), msg.size());

    std::string reply;
    char buf[1024];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) > 0) reply.append(buf, static_cast<size_t>(n));
    std::fputs(reply.c_str(), stdout);

    close(fd);
    return 0;
}