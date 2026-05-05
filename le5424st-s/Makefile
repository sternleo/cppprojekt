CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic -I../clientserver/include
CLIENTSERVER_LIB = ../clientserver/lib/libclientserver.a

CLIENTSERVER_SRC = \
    clientserver/src/connection.cc \
    clientserver/src/server.cc

COMMON_SERVER_SRC = \
	src/message_handler.cc \
	src/server_app.cc

MEMORY_SERVER_SRC = \
	src/memory_database.cc \
	src/memory_server.cc

DISK_SERVER_SRC = \
	src/disk_database.cc \
	src/disk_server.cc

CLIENT_SRC = \
	src/message_handler.cc \
	src/client.cc

all: memory_server disk_server client

memory_server: $(COMMON_SERVER_SRC) $(MEMORY_SERVER_SRC)
	$(CXX) $(CXXFLAGS) -o memory_server $(COMMON_SERVER_SRC) $(MEMORY_SERVER_SRC) $(CLIENTSERVER_LIB)

disk_server: $(COMMON_SERVER_SRC) $(DISK_SERVER_SRC)
	$(CXX) $(CXXFLAGS) -o disk_server $(COMMON_SERVER_SRC) $(DISK_SERVER_SRC) $(CLIENTSERVER_LIB)

client: $(CLIENT_SRC)
	$(CXX) $(CXXFLAGS) -o client $(CLIENT_SRC) $(CLIENTSERVER_LIB)

install: all
	mkdir -p bin
	cp memory_server disk_server client bin/

clean:
	rm -f memory_server disk_server client
	rm -f bin/memory_server bin/disk_server bin/client

.PHONY: all install clean