#include "memory_database.h"
#include "server_app.h"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: memory_server <port>\n";
        return 1;
    }

    int port = -1;

    try {
        port = std::stoi(argv[1]);
    } catch (const std::exception& e) {
        std::cerr << "Wrong port number: " << argv[1] << '\n';
        return 1;
    }

    MemoryDatabase database;
    runServer(port, database);

    return 0;
}