// chat_server.cpp - Multi-user chat server using select() (Requirements R1-R11)
#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <vector>
#include "net.hpp"

struct Client {
    net::Socket sock;
    std::string nick;
    std::string inbuf;
};

static bool is_valid_nick(const std::string& n) {
    if (n.empty() || n.size() > 16) return false;
    for (unsigned char c : n) {
        if (!std::isalnum(c) && c != '_') return false;
    }
    return true;
}

static bool nick_in_use(const std::vector<Client>& clients, const std::string& n, size_t skip_idx) {
    for (size_t i = 0; i < clients.size(); ++i) {
        if (i != skip_idx && clients[i].nick == n) return true;
    }
    return false;
}

static void broadcast(std::vector<Client>& clients, const std::string& msg, socket_t exclude = INVALID_SOCK) {
    std::string out = msg + "\n";
    for (auto& c : clients) {
        if (c.sock.get() != exclude) {
            net::send_all(c.sock.get(), out.data(), out.size());
        }
    }
}

static void send_line(socket_t s, const std::string& msg) {
    std::string out = msg + "\n";
    net::send_all(s, out.data(), out.size());
}

int main(int argc, char** argv) {
    const char* port = (argc > 1) ? argv[1] : "6000";
    try {
        net::Runtime runtime;
        net::Socket listener = net::tcp_listen(port);
        std::cout << "Chat server listening on port " << port << "\n";

        std::vector<Client> clients;
        int next_id = 1;

        for (;;) {
            fd_set readfds;
            FD_ZERO(&readfds);
            FD_SET(listener.get(), &readfds);
            socket_t max_fd = listener.get();

            for (const auto& c : clients) {
                FD_SET(c.sock.get(), &readfds);
                if (c.sock.get() > max_fd) max_fd = c.sock.get();
            }

            int ready = select(static_cast<int>(max_fd) + 1, &readfds, nullptr, nullptr, nullptr);
            if (ready < 0) {
                std::cerr << "select error: " << net::error_text(net::last_error()) << "\n";
                continue;
            }

            // Check new incoming connection
            if (FD_ISSET(listener.get(), &readfds)) {
                net::Socket new_sock(accept(listener.get(), nullptr, nullptr));
                if (new_sock.valid()) {
                    if (clients.size() >= 60) {
                        send_line(new_sock.get(), "Error: server full (max 60 clients)");
                    } else {
                        std::string default_nick = "user" + std::to_string(next_id++);
                        socket_t raw_fd = new_sock.get();
                        clients.push_back(Client{std::move(new_sock), default_nick, ""});
                        send_line(raw_fd, "Welcome! Your name is " + default_nick);
                        broadcast(clients, default_nick + " joined", raw_fd);
                        std::cout << default_nick << " connected\n";
                    }
                }
            }

            // Check existing clients for incoming data
            for (size_t i = 0; i < clients.size(); ) {
                socket_t fd = clients[i].sock.get();
                if (!FD_ISSET(fd, &readfds)) {
                    ++i;
                    continue;
                }

                char buf[1024];
                long long n = net::recv_some(fd, buf, sizeof buf);
                if (n <= 0) {
                    std::string left_nick = clients[i].nick;
                    std::cout << left_nick << " disconnected\n";
                    clients.erase(clients.begin() + static_cast<ptrdiff_t>(i));
                    broadcast(clients, left_nick + " left");
                    continue;
                }

                clients[i].inbuf.append(buf, static_cast<size_t>(n));
                bool disconnected = false;

                // Process all complete lines in buffer
                size_t pos;
                while ((pos = clients[i].inbuf.find('\n')) != std::string::npos) {
                    std::string line = clients[i].inbuf.substr(0, pos);
                    clients[i].inbuf.erase(0, pos + 1);
                    if (!line.empty() && line.back() == '\r') line.pop_back();

                    if (line.empty()) continue;

                    if (line == "/quit") {
                        disconnected = true;
                        break;
                    } else if (line == "/who") {
                        std::string list = "Users:";
                        for (const auto& c : clients) list += " " + c.nick;
                        send_line(fd, list);
                    } else if (line.rfind("/nick", 0) == 0) {
                        std::string new_nick = (line.size() > 6) ? line.substr(6) : "";
                        if (!is_valid_nick(new_nick)) {
                            send_line(fd, "Error: invalid name (1-16 alphanumeric or _)");
                        } else if (nick_in_use(clients, new_nick, i)) {
                            send_line(fd, "Error: that name is in use");
                        } else {
                            std::string old_nick = clients[i].nick;
                            clients[i].nick = new_nick;
                            broadcast(clients, old_nick + " is now " + new_nick);
                        }
                    } else if (line[0] == '/') {
                        send_line(fd, "Error: unknown command");
                    } else {
                        broadcast(clients, clients[i].nick + ": " + line, fd);
                    }
                }

                if (disconnected) {
                    std::string left_nick = clients[i].nick;
                    std::cout << left_nick << " quit\n";
                    clients.erase(clients.begin() + static_cast<ptrdiff_t>(i));
                    broadcast(clients, left_nick + " left");
                } else if (clients[i].inbuf.size() > 1024) {
                    send_line(fd, "Error: line too long (max 1024 bytes)");
                    clients[i].inbuf.clear();
                    ++i;
                } else {
                    ++i;
                }
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
