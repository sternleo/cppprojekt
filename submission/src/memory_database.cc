#include "memory_database.h"

#include <algorithm>

Newsgroup* MemoryDatabase::findGroup(int groupId) {
    for (auto& group : groups) {
        if (group.id == groupId) {
            return &group;
        }
    }

    return nullptr;
}

const Newsgroup* MemoryDatabase::findGroup(int groupId) const {
    for (const auto& group : groups) {
        if (group.id == groupId) {
            return &group;
        }
    }

    return nullptr;
}

std::vector<GroupInfo> MemoryDatabase::listNewsgroups() const {
    std::vector<GroupInfo> result;

    for (const auto& group : groups) {
        result.push_back({group.id, group.name});
    }

    return result;
}

bool MemoryDatabase::createNewsgroup(const std::string& name) {
    for (const auto& group : groups) {
        if (group.name == name) {
            return false;
        }
    }

    groups.push_back({nextGroupId++, name, {}, 1});
    return true;
}

bool MemoryDatabase::deleteNewsgroup(int groupId) {
    auto it = std::find_if(groups.begin(), groups.end(),
        [groupId](const Newsgroup& group) {
            return group.id == groupId;
        });

    if (it == groups.end()) {
        return false;
    }

    groups.erase(it);
    return true;
}

std::optional<std::vector<ArticleInfo>> MemoryDatabase::listArticles(int groupId) const {
    const Newsgroup* group = findGroup(groupId);

    if (group == nullptr) {
        return std::nullopt;
    }

    std::vector<ArticleInfo> result;

    for (const auto& article : group->articles) {
        result.push_back({article.id, article.title});
    }

    return result;
}

bool MemoryDatabase::createArticle(
    int groupId,
    const std::string& title,
    const std::string& author,
    const std::string& text
) {
    Newsgroup* group = findGroup(groupId);

    if (group == nullptr) {
        return false;
    }

    Article article;
    article.id = group->nextArticleId++;
    article.title = title;
    article.author = author;
    article.text = text;

    group->articles.push_back(article);

    return true;
}

Database::DeleteArticleResult MemoryDatabase::deleteArticle(int groupId, int articleId) {
    Newsgroup* group = findGroup(groupId);

    if (group == nullptr) {
        return DeleteArticleResult::NO_GROUP;
    }

    auto it = std::find_if(group->articles.begin(), group->articles.end(),
        [articleId](const Article& article) {
            return article.id == articleId;
        });

    if (it == group->articles.end()) {
        return DeleteArticleResult::NO_ARTICLE;
    }

    group->articles.erase(it);
    return DeleteArticleResult::OK;
}

Database::GetArticleResult MemoryDatabase::getArticle(int groupId, int articleId) const {
    const Newsgroup* group = findGroup(groupId);

    if (group == nullptr) {
        return {GetArticleResultType::NO_GROUP, {}};
    }

    for (const auto& article : group->articles) {
        if (article.id == articleId) {
            return {GetArticleResultType::OK, article};
        }
    }

    return {GetArticleResultType::NO_ARTICLE, {}};
}