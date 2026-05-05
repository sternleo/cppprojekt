#include "disk_database.h"
#include "server_app.h"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: disk_server <port> <database-directory>\n";
        return 1;
    }

    int port = -1;

    try {
        port = std::stoi(argv[1]);
    } catch (const std::exception& e) {
        std::cerr << "Wrong port number: " << argv[1] << '\n';
        return 1;
    }

    try {
        DiskDatabase database(argv[2]);
        runServer(port, database);
    } catch (const std::exception& e) {
        std::cerr << "Server error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}