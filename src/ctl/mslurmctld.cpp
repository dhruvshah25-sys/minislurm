#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

constexpr const char* kSocketPath = "/tmp/minislurm.sock";

struct Job {
    int id;
    std::string state;
    std::string cmd;
};

std::vector<Job> jobs;
int next_id = 1;

std::string handle(std::string line) {
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) line.pop_back();

    if (line == "PING") return "PONG\n";

    if (line.rfind("SUBMIT ", 0) == 0) {
        Job j{next_id++, "PENDING", line.substr(7)};
        std::string reply = "OK " + std::to_string(j.id) + "\n";
        jobs.push_back(j);
        return reply;
    }

    if (line == "LIST") {
        if (jobs.empty()) return "EMPTY\n";
        std::string out;
        for (const auto& j : jobs) {
            out += std::to_string(j.id) + " " + j.state + " " + j.cmd + "\n";
        }
        return out;
    }

    return "ERR unknown command\n";
}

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

        char buf[4096];
        ssize_t n = read(cli, buf, sizeof(buf) - 1);
        if (n > 0) {
            buf[n] = '\0';
            std::string reply = handle(std::string(buf));
            (void)write(cli, reply.data(), reply.size());
        }
        close(cli);
    }
}