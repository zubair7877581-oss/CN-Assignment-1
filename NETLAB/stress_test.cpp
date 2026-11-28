// stress_test.cpp - Bonus: Demonstrate single-threaded web_server blocking/exhaustion
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>
#include "net.hpp"

int main(int argc, char** argv) {
    const char* host = (argc > 1) ? argv[1] : "127.0.0.1";
    const char* port = (argc > 2) ? argv[2] : "8080";
    int count = (argc > 3) ? std::stoi(argv[3]) : 20;

    try {
        net::Runtime runtime;
        std::vector<net::Socket> sockets;
        std::cout << "Opening " << count << " idle connections to " << host << ":" << port << "...\n";

        for (int i = 0; i < count; ++i) {
            sockets.push_back(net::tcp_connect(host, port));
            std::cout << "Connected socket #" << (i + 1) << " (sending nothing)\n";
        }

        std::cout << "All " << count << " connections held open! Try opening http://localhost:"
                  << port << "/ in browser now — it will hang/delay!\n";
        std::this_thread::sleep_for(std::chrono::seconds(15));
    } catch (const std::exception& e) {
        std::cerr << "Stopped/Error: " << e.what() << "\n";
    }
    return 0;
}