// partial_test.cpp - R9 Partial Line Test
#include <chrono>
#include <iostream>
#include <thread>
#include "net.hpp"

int main() {
    try {
        net::Runtime runtime;
        net::Socket s = net::tcp_connect("127.0.0.1", "6000");
        net::send_all(s.get(), "Hel", 3);
        std::cout << "Sent 'Hel' (waiting 2 seconds)...\n";
        std::this_thread::sleep_for(std::chrono::seconds(2));
        net::send_all(s.get(), "lo\n", 3);
        std::cout << "Sent 'lo\\n'!\n";
        std::this_thread::sleep_for(std::chrono::seconds(1));
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
    }
    return 0;
}