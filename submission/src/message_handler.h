#ifndef MESSAGE_HANDLER_H
#define MESSAGE_HANDLER_H

#include "connection.h"
#include "protocol.h"

#include <string>

struct ProtocolError {};

class MessageHandler {
public:
    explicit MessageHandler(Connection& conn);

    void sendCode(Protocol code) const;
    Protocol recvCode() const;

    void sendInt(int value) const;
    int recvInt() const;

    void sendNumberParam(int value) const;
    int recvNumberParam() const;

    void sendStringParam(const std::string& value) const;
    std::string recvStringParam() const;

    void expectCode(Protocol expected) const;

private:
    Connection& conn;
};

#endif