#include "connection.h"
#include "connectionclosedexception.h"
#include "message_handler.h"
#include "protocol.h"

#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

int readIntFromUser(const std::string& prompt) {
    while (true) {
        std::cout << prompt;

        int value;
        if (std::cin >> value) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }

        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Enter a valid number.\n";
    }
}

std::string readLineFromUser(const std::string& prompt) {
    std::cout << prompt;

    std::string value;
    std::getline(std::cin, value);

    return value;
}

std::string readArticleText() {
    std::cout << "Enter article text. End with single line containing only .\n";

    std::string text;
    std::string line;

    while (std::getline(std::cin, line)) {
        if (line == ".") {
            break;
        }

        text += line;
        text += '\n';
    }

    return text;
}

void expectAnswerEnd(MessageHandler& mh) {
    mh.expectCode(Protocol::ANS_END);
}

void listGroups(MessageHandler& mh) {
    mh.sendCode(Protocol::COM_LIST_NG);
    mh.sendCode(Protocol::COM_END);

    mh.expectCode(Protocol::ANS_LIST_NG);

    int count = mh.recvNumberParam();

    if (count == 0) {
        std::cout << "No newsgroups.\n";
    } else {
        for (int i = 0; i < count; ++i) {
            int id = mh.recvNumberParam();
            std::string name = mh.recvStringParam();

            std::cout << id << ": " << name << '\n';
        }
    }

    expectAnswerEnd(mh);
}

void createGroup(MessageHandler& mh) {
    std::string name = readLineFromUser("Group name: ");

    mh.sendCode(Protocol::COM_CREATE_NG);
    mh.sendStringParam(name);
    mh.sendCode(Protocol::COM_END);

    mh.expectCode(Protocol::ANS_CREATE_NG);

    Protocol status = mh.recvCode();

    if (status == Protocol::ANS_ACK) {
        std::cout << "Newsgroup created.\n";
    } else if (status == Protocol::ANS_NAK) {
        mh.expectCode(Protocol::ERR_NG_ALREADY_EXISTS);
        std::cout << "Newsgroup already exists.\n";
    } else {
        throw ProtocolError{};
    }

    expectAnswerEnd(mh);
}

void deleteGroup(MessageHandler& mh) {
    int groupId = readIntFromUser("Group id: ");

    mh.sendCode(Protocol::COM_DELETE_NG);
    mh.sendNumberParam(groupId);
    mh.sendCode(Protocol::COM_END);

    mh.expectCode(Protocol::ANS_DELETE_NG);

    Protocol status = mh.recvCode();

    if (status == Protocol::ANS_ACK) {
        std::cout << "Newsgroup deleted.\n";
    } else if (status == Protocol::ANS_NAK) {
        mh.expectCode(Protocol::ERR_NG_DOES_NOT_EXIST);
        std::cout << "Newsgroup does not exist.\n";
    } else {
        throw ProtocolError{};
    }

    expectAnswerEnd(mh);
}

void listArticles(MessageHandler& mh) {
    int groupId = readIntFromUser("Group id: ");

    mh.sendCode(Protocol::COM_LIST_ART);
    mh.sendNumberParam(groupId);
    mh.sendCode(Protocol::COM_END);

    mh.expectCode(Protocol::ANS_LIST_ART);

    Protocol status = mh.recvCode();

    if (status == Protocol::ANS_ACK) {
        int count = mh.recvNumberParam();

        if (count == 0) {
            std::cout << "No articles.\n";
        } else {
            for (int i = 0; i < count; ++i) {
                int id = mh.recvNumberParam();
                std::string title = mh.recvStringParam();

                std::cout << id << ": " << title << '\n';
            }
        }
    } else if (status == Protocol::ANS_NAK) {
        mh.expectCode(Protocol::ERR_NG_DOES_NOT_EXIST);
        std::cout << "Newsgroup does not exist.\n";
    } else {
        throw ProtocolError{};
    }

    expectAnswerEnd(mh);
}

void createArticle(MessageHandler& mh) {
    int groupId = readIntFromUser("Group id: ");
    std::string title = readLineFromUser("Title: ");
    std::string author = readLineFromUser("Author: ");
    std::string text = readArticleText();

    mh.sendCode(Protocol::COM_CREATE_ART);
    mh.sendNumberParam(groupId);
    mh.sendStringParam(title);
    mh.sendStringParam(author);
    mh.sendStringParam(text);
    mh.sendCode(Protocol::COM_END);

    mh.expectCode(Protocol::ANS_CREATE_ART);

    Protocol status = mh.recvCode();

    if (status == Protocol::ANS_ACK) {
        std::cout << "Article created.\n";
    } else if (status == Protocol::ANS_NAK) {
        mh.expectCode(Protocol::ERR_NG_DOES_NOT_EXIST);
        std::cout << "Newsgroup does not exist.\n";
    } else {
        throw ProtocolError{};
    }

    expectAnswerEnd(mh);
}

void readArticle(MessageHandler& mh) {
    int groupId = readIntFromUser("Group id: ");
    int articleId = readIntFromUser("Article id: ");

    mh.sendCode(Protocol::COM_GET_ART);
    mh.sendNumberParam(groupId);
    mh.sendNumberParam(articleId);
    mh.sendCode(Protocol::COM_END);

    mh.expectCode(Protocol::ANS_GET_ART);

    Protocol status = mh.recvCode();

    if (status == Protocol::ANS_ACK) {
        std::string title = mh.recvStringParam();
        std::string author = mh.recvStringParam();
        std::string text = mh.recvStringParam();

        std::cout << "Title: " << title << '\n';
        std::cout << "Author: " << author << '\n';
        std::cout << "Text:\n" << text;
    } else if (status == Protocol::ANS_NAK) {
        Protocol error = mh.recvCode();

        if (error == Protocol::ERR_NG_DOES_NOT_EXIST) {
            std::cout << "Newsgroup does not exist.\n";
        } else if (error == Protocol::ERR_ART_DOES_NOT_EXIST) {
            std::cout << "Article does not exist.\n";
        } else {
            throw ProtocolError{};
        }
    } else {
        throw ProtocolError{};
    }

    expectAnswerEnd(mh);
}

void deleteArticle(MessageHandler& mh) {
    int groupId = readIntFromUser("Group id: ");
    int articleId = readIntFromUser("Article id: ");

    mh.sendCode(Protocol::COM_DELETE_ART);
    mh.sendNumberParam(groupId);
    mh.sendNumberParam(articleId);
    mh.sendCode(Protocol::COM_END);

    mh.expectCode(Protocol::ANS_DELETE_ART);

    Protocol status = mh.recvCode();

    if (status == Protocol::ANS_ACK) {
        std::cout << "Article deleted.\n";
    } else if (status == Protocol::ANS_NAK) {
        Protocol error = mh.recvCode();

        if (error == Protocol::ERR_NG_DOES_NOT_EXIST) {
            std::cout << "Newsgroup does not exist.\n";
        } else if (error == Protocol::ERR_ART_DOES_NOT_EXIST) {
            std::cout << "Article does not exist.\n";
        } else {
            throw ProtocolError{};
        }
    } else {
        throw ProtocolError{};
    }

    expectAnswerEnd(mh);
}

void printHelp() {
    std::cout
        << "Commands:\n"
        << "  help             show this help\n"
        << "  list-groups      list all newsgroups\n"
        << "  create-group     create a newsgroup\n"
        << "  delete-group     delete a newsgroup\n"
        << "  list-articles    list articles in a newsgroup\n"
        << "  create-article   create an article\n"
        << "  read-article     read an article\n"
        << "  delete-article   delete an article\n"
        << "  quit             exit client\n";
}

void runClient(Connection& conn) {
    MessageHandler mh(conn);

    printHelp();

    while (true) {
        std::cout << "news> ";

        std::string command;
        if (!std::getline(std::cin, command)) {
            break;
        }

        try {
            if (command == "help") {
                printHelp();
            } else if (command == "list-groups") {
                listGroups(mh);
            } else if (command == "create-group") {
                createGroup(mh);
            } else if (command == "delete-group") {
                deleteGroup(mh);
            } else if (command == "list-articles") {
                listArticles(mh);
            } else if (command == "create-article") {
                createArticle(mh);
            } else if (command == "read-article") {
                readArticle(mh);
            } else if (command == "delete-article") {
                deleteArticle(mh);
            } else if (command == "quit") {
                break;
            } else if (!command.empty()) {
                std::cout << "Unknown command. Type help.\n";
            }
        } catch (ConnectionClosedException&) {
            std::cout << "Server closed the connection.\n";
            break;
        } catch (ProtocolError&) {
            std::cout << "Protocol error. Exiting.\n";
            break;
        }
    }
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: client host port\n";
        return 1;
    }

    int port = -1;

    try {
        port = std::stoi(argv[2]);
    } catch (const std::exception& e) {
        std::cerr << "Invalid port number: " << argv[2] << '\n';
        return 1;
    }

    Connection conn(argv[1], port);

    if (!conn.isConnected()) {
        std::cerr << "Could not connect to server.\n";
        return 1;
    }

    runClient(conn);

    return 0;
}