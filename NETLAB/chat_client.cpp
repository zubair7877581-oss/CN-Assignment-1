// chat_client.cpp - Multi-user chat client (2 threads: send + receive)
#include <atomic>
#include <iostream>
#include <string>
#include <thread>
#include "net.hpp"

int main(int argc, char** argv) {
    const char* host = (argc > 1) ? argv[1] : "127.0.0.1";
    const char* port = (argc > 2) ? argv[2] : "6000";
    try {
        net::Runtime runtime;
        net::Socket s = net::tcp_connect(host, port);
        std::atomic<bool> running{true};

        // Thread 1: Receive messages from server and print
        std::thread receiver([&]() {
            char buf[1024];
            while (running) {
                long long n = net::recv_some(s.get(), buf, sizeof buf);
                if (n <= 0) {
                    if (running) {
                        std::cout << "\n[Disconnected from server]\n";
                        running = false;
                    }
                    break;
                }
                std::cout.write(buf, static_cast<std::streamsize>(n));
                std::cout.flush();
            }
        });

        // Main thread: Read keyboard input and send to server
        std::string line;
        while (running && std::getline(std::cin, line)) {
            line += "\n";
            if (!net::send_all(s.get(), line.data(), line.size())) break;
            if (line == "/quit\n") {
                running = false;
                break;
            }
        }

        running = false;
        net::shutdown_send(s.get());
        s.reset();
        if (receiver.joinable()) receiver.join();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}