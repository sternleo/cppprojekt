#include "message_handler.h"

MessageHandler::MessageHandler(Connection& conn)
    : conn(conn) {}

void MessageHandler::sendCode(Protocol code) const {
    conn.write(static_cast<unsigned char>(code));
}

Protocol MessageHandler::recvCode() const {
    return static_cast<Protocol>(conn.read());
}

void MessageHandler::sendInt(int value) const {
    conn.write(static_cast<unsigned char>((value >> 24) & 0xFF));
    conn.write(static_cast<unsigned char>((value >> 16) & 0xFF));
    conn.write(static_cast<unsigned char>((value >> 8) & 0xFF));
    conn.write(static_cast<unsigned char>(value & 0xFF));
}

int MessageHandler::recvInt() const {
    int b1 = conn.read();
    int b2 = conn.read();
    int b3 = conn.read();
    int b4 = conn.read();

    return (b1 << 24) | (b2 << 16) | (b3 << 8) | b4;
}

void MessageHandler::sendNumberParam(int value) const {
    sendCode(Protocol::PAR_NUM);
    sendInt(value);
}

int MessageHandler::recvNumberParam() const {
    expectCode(Protocol::PAR_NUM);
    return recvInt();
}

void MessageHandler::sendStringParam(const std::string& value) const {
    sendCode(Protocol::PAR_STRING);
    sendInt(static_cast<int>(value.size()));

    for (char ch : value) {
        conn.write(static_cast<unsigned char>(ch));
    }
}

std::string MessageHandler::recvStringParam() const {
    expectCode(Protocol::PAR_STRING);

    int length = recvInt();

    if (length < 0) {
        throw ProtocolError{};
    }

    std::string result;
    result.reserve(static_cast<std::size_t>(length));

    for (int i = 0; i < length; ++i) {
        result.push_back(static_cast<char>(conn.read()));
    }

    return result;
}

void MessageHandler::expectCode(Protocol expected) const {
    Protocol actual = recvCode();

    if (actual != expected) {
        throw ProtocolError{};
    }
}