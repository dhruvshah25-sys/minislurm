#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cstdio>
#include <cstring>
#include <string>

constexpr const char* kSocketPath = "/tmp/minislurm.sock";

int main() {
    int srv = socket(AF_UNIX, SOCK_STREAM, 0);
    if (srv < 0) { perror("socket"); return 1; }

    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::strncpy(addr.sun_path, kSocketPath, sizeof(addr.sun_path) - 1);

    unlink(kSocketPath);
    if (bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) { perror("bind"); return 1; }
    if (listen(srv, 8) < 0) { perror("listen"); return 1; }

    std::printf("mslurmctld listening on %s\n", kSocketPath);
    std::fflush(stdout);

    for (;;) {
        int cli = accept(srv, nullptr, nullptr);
        if (cli < 0) { perror("accept"); continue; }

        char buf[256];
        ssize_t n = read(cli, buf, sizeof(buf) - 1);
        if (n > 0) {
            buf[n] = '\0';
            std::string line(buf);
            std::string reply = (line.rfind("PING", 0) == 0) ? "PONG\n" : "ERR unknown command\n";
            (void)write(cli, reply.data(), reply.size());
        }
        close(cli);
    }
}