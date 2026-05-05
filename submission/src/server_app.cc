#include "server_app.h"

#include "connection.h"
#include "connectionclosedexception.h"
#include "message_handler.h"
#include "protocol.h"
#include "server.h"

#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void handleListNewsgroups(MessageHandler& mh, Database& db) {
    mh.expectCode(Protocol::COM_END);

    auto groups = db.listNewsgroups();

    mh.sendCode(Protocol::ANS_LIST_NG);
    mh.sendNumberParam(static_cast<int>(groups.size()));

    for (const auto& group : groups) {
        mh.sendNumberParam(group.id);
        mh.sendStringParam(group.name);
    }

    mh.sendCode(Protocol::ANS_END);
}

void handleCreateNewsgroup(MessageHandler& mh, Database& db) {
    std::string name = mh.recvStringParam();
    mh.expectCode(Protocol::COM_END);

    mh.sendCode(Protocol::ANS_CREATE_NG);

    if (db.createNewsgroup(name)) {
        mh.sendCode(Protocol::ANS_ACK);
    } else {
        mh.sendCode(Protocol::ANS_NAK);
        mh.sendCode(Protocol::ERR_NG_ALREADY_EXISTS);
    }

    mh.sendCode(Protocol::ANS_END);
}

void handleDeleteNewsgroup(MessageHandler& mh, Database& db) {
    int groupId = mh.recvNumberParam();
    mh.expectCode(Protocol::COM_END);

    mh.sendCode(Protocol::ANS_DELETE_NG);

    if (db.deleteNewsgroup(groupId)) {
        mh.sendCode(Protocol::ANS_ACK);
    } else {
        mh.sendCode(Protocol::ANS_NAK);
        mh.sendCode(Protocol::ERR_NG_DOES_NOT_EXIST);
    }

    mh.sendCode(Protocol::ANS_END);
}

void handleListArticles(MessageHandler& mh, Database& db) {
    int groupId = mh.recvNumberParam();
    mh.expectCode(Protocol::COM_END);

    auto result = db.listArticles(groupId);

    mh.sendCode(Protocol::ANS_LIST_ART);

    if (!result.has_value()) {
        mh.sendCode(Protocol::ANS_NAK);
        mh.sendCode(Protocol::ERR_NG_DOES_NOT_EXIST);
    } else {
        mh.sendCode(Protocol::ANS_ACK);
        mh.sendNumberParam(static_cast<int>(result->size()));

        for (const auto& article : *result) {
            mh.sendNumberParam(article.id);
            mh.sendStringParam(article.title);
        }
    }

    mh.sendCode(Protocol::ANS_END);
}

void handleCreateArticle(MessageHandler& mh, Database& db) {
    int groupId = mh.recvNumberParam();
    std::string title = mh.recvStringParam();
    std::string author = mh.recvStringParam();
    std::string text = mh.recvStringParam();
    mh.expectCode(Protocol::COM_END);

    mh.sendCode(Protocol::ANS_CREATE_ART);

    if (db.createArticle(groupId, title, author, text)) {
        mh.sendCode(Protocol::ANS_ACK);
    } else {
        mh.sendCode(Protocol::ANS_NAK);
        mh.sendCode(Protocol::ERR_NG_DOES_NOT_EXIST);
    }

    mh.sendCode(Protocol::ANS_END);
}

void handleDeleteArticle(MessageHandler& mh, Database& db) {
    int groupId = mh.recvNumberParam();
    int articleId = mh.recvNumberParam();
    mh.expectCode(Protocol::COM_END);

    auto result = db.deleteArticle(groupId, articleId);

    mh.sendCode(Protocol::ANS_DELETE_ART);

    if (result == Database::DeleteArticleResult::OK) {
        mh.sendCode(Protocol::ANS_ACK);
    } else {
        mh.sendCode(Protocol::ANS_NAK);

        if (result == Database::DeleteArticleResult::NO_GROUP) {
            mh.sendCode(Protocol::ERR_NG_DOES_NOT_EXIST);
        } else {
            mh.sendCode(Protocol::ERR_ART_DOES_NOT_EXIST);
        }
    }

    mh.sendCode(Protocol::ANS_END);
}

void handleGetArticle(MessageHandler& mh, Database& db) {
    int groupId = mh.recvNumberParam();
    int articleId = mh.recvNumberParam();
    mh.expectCode(Protocol::COM_END);

    auto result = db.getArticle(groupId, articleId);

    mh.sendCode(Protocol::ANS_GET_ART);

    if (result.type == Database::GetArticleResultType::OK) {
        mh.sendCode(Protocol::ANS_ACK);
        mh.sendStringParam(result.article.title);
        mh.sendStringParam(result.article.author);
        mh.sendStringParam(result.article.text);
    } else {
        mh.sendCode(Protocol::ANS_NAK);

        if (result.type == Database::GetArticleResultType::NO_GROUP) {
            mh.sendCode(Protocol::ERR_NG_DOES_NOT_EXIST);
        } else {
            mh.sendCode(Protocol::ERR_ART_DOES_NOT_EXIST);
        }
    }

    mh.sendCode(Protocol::ANS_END);
}

void handleCommand(const std::shared_ptr<Connection>& conn, Database& db) {
    MessageHandler mh(*conn);

    Protocol command = mh.recvCode();

    switch (command) {
        case Protocol::COM_LIST_NG:
            handleListNewsgroups(mh, db);
            break;

        case Protocol::COM_CREATE_NG:
            handleCreateNewsgroup(mh, db);
            break;

        case Protocol::COM_DELETE_NG:
            handleDeleteNewsgroup(mh, db);
            break;

        case Protocol::COM_LIST_ART:
            handleListArticles(mh, db);
            break;

        case Protocol::COM_CREATE_ART:
            handleCreateArticle(mh, db);
            break;

        case Protocol::COM_DELETE_ART:
            handleDeleteArticle(mh, db);
            break;

        case Protocol::COM_GET_ART:
            handleGetArticle(mh, db);
            break;

        default:
            throw ProtocolError{};
    }
}

} // namespace

void runServer(int port, Database& database) {
    Server server(port);

    if (!server.isReady()) {
        std::cerr << "Server init failed on port " << port << '\n';
        std::exit(1);
    }

    std::cout << "Server started on port " << port << '\n';

    while (true) {
        auto conn = server.waitForActivity();

        if (conn == nullptr) {
            auto newConnection = std::make_shared<Connection>();
            server.registerConnection(newConnection);
            std::cout << "New client connected\n";
        } else {
            try {
                handleCommand(conn, database);
            } catch (ConnectionClosedException&) {
                server.deregisterConnection(conn);
                std::cout << "Client disconnected\n";
            } catch (ProtocolError&) {
                server.deregisterConnection(conn);
                std::cout << "Client disconnected due to error\n";
            }
        }
    }
}