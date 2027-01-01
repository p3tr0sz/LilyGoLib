/**
 * @file  phone_link_sim.cpp
 * @brief The link to a phone over TCP. Only in the simulator: it has no password.
 */
#ifndef ARDUINO

#include "../mesh_phone.h"
#include "../phone_session.h"
#include "../stream_frames.h"

#include "core/time/clock.h"

#include <array>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>

namespace mesh_phone {

namespace {

constexpr size_t MOST_TO_WRITE = 8 * 1024;         /* a phone that does not read gets no more than this ahead */
constexpr int MOST_READS_A_TICK = 4;

bool is_set(const char *name)
{
    const char *const value = getenv(name);
    return value && *value == '1';
}

bool make_non_blocking(int socket) { return fcntl(socket, F_SETFL, fcntl(socket, F_GETFL, 0) | O_NONBLOCK) == 0; }

/* A socket that is closed with it. */
class Socket {
public:
    explicit Socket(int number) : number_(number) {}
    ~Socket() { close(number_); }
    Socket(const Socket &) = delete;
    Socket &operator=(const Socket &) = delete;
    int number() const { return number_; }

private:
    const int number_;
};

class TcpPhone {
public:
    TcpPhone(int socket, const PhoneParts &parts, uint32_t node_count) : socket_(socket), session_(parts), node_count_(node_count) {}

    uint32_t node_count() const { return node_count_; }

    /* false: it is over. */
    bool tick()
    {
        if (!read()) return false;
        while (to_write_.size() < MOST_TO_WRITE && write_next()) {}
        return send_out() && !session_.has_ended();
    }

private:
    bool take_bytes()
    {
        for (; taken_ < got_; taken_++) {
            if (!session_.can_take()) return false;
            if (const auto message = frames_.take(bytes_[taken_])) session_.take(*message);
        }
        return true;
    }

    bool read()
    {
        for (int i = 0; i < MOST_READS_A_TICK && take_bytes(); i++) {
            const ssize_t got = recv(socket_.number(), bytes_.data(), bytes_.size(), 0);
            if (got == 0) return false;
            if (got < 0) return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
            got_ = static_cast<size_t>(got);
            taken_ = 0;
        }
        return true;
    }

    bool write_next()
    {
        uint8_t message[FRAME_HEADER + LONGEST_MESSAGE];
        const size_t size = session_.next(message + FRAME_HEADER);
        if (!size) return false;
        write_frame_header(size, message);
        to_write_.append(reinterpret_cast<const char *>(message), FRAME_HEADER + size);
        return true;
    }

    bool send_out()
    {
        if (to_write_.empty()) return true;
        const ssize_t sent = send(socket_.number(), to_write_.data(), to_write_.size(), 0);
        if (sent < 0) return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
        to_write_.erase(0, static_cast<size_t>(sent));
        return true;
    }

    Socket socket_;
    PhoneSession session_;
    StreamFrames frames_;
    const uint32_t node_count_;
    std::array<uint8_t, 1024> bytes_ = {};
    size_t got_ = 0, taken_ = 0;
    std::string to_write_;
};

class TcpLink {
public:
    explicit TcpLink(int socket) : socket_(socket) { mesh::shared_node().want_for_phone(); }

    void tick()
    {
        mesh::MeshSession *const node = mesh::shared_node().session_for_phone();
        const uint32_t node_count = mesh::shared_node().opened_count();
        if (phone_ && (!node || phone_->node_count() != node_count)) phone_.reset();
        welcome(node, node_count);
        if (phone_ && !phone_->tick()) phone_.reset();
    }

private:
    /* The newest one counts: the app connects again when it has lost the old connection, which may look alive from here. Without a node
     * there is nothing to say, and the app tries again. */
    void welcome(mesh::MeshSession *node, uint32_t node_count)
    {
        const int socket = accept(socket_.number(), nullptr, nullptr);
        if (socket < 0) return;
        if (!node || !make_non_blocking(socket)) {
            close(socket);
            return;
        }
        phone_ = std::make_unique<TcpPhone>(socket, PhoneParts{ *node, clock_for_phone(), milliseconds_since_start }, node_count);
    }

    Socket socket_;
    std::unique_ptr<TcpPhone> phone_;
};

/* -1: it cannot be had. */
int listening_socket(uint16_t port)
{
    const int listening = socket(AF_INET, SOCK_STREAM, 0);
    if (listening < 0) return -1;
    const int yes = 1;
    setsockopt(listening, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(is_set("TWATCH_SIM_MESH_PHONE_ANY") ? INADDR_ANY : INADDR_LOOPBACK);
    if (bind(listening, reinterpret_cast<const sockaddr *>(&address), sizeof(address)) == 0 && listen(listening, 1) == 0
        && make_non_blocking(listening)) return listening;
    perror("[mesh phone] listen");
    close(listening);
    return -1;
}

/* Never destroyed, like the node: when the simulator quits, what it uses may have gone before. nullptr: nobody asked for it. */
TcpLink *start_link()
{
    const char *const port = getenv("TWATCH_SIM_MESH_PHONE");
    const int number = port ? atoi(port) : 0;
    if (number <= 0 || number > UINT16_MAX) return nullptr;
    const int listening = listening_socket(static_cast<uint16_t>(number));
    if (listening < 0) return nullptr;
    signal(SIGPIPE, SIG_IGN);               /* a phone that has gone is an error of send() */
    printf("[mesh phone] waits on port %d\n", number);
    return new TcpLink(listening);
}

}   // namespace

}   // namespace mesh_phone

void poll_simulated_phone_link()
{
    static mesh_phone::TcpLink *const link = mesh_phone::start_link();
    if (link) link->tick();
}

#endif /* !ARDUINO */
