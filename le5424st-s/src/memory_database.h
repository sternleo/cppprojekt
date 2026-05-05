#ifndef MEMORY_DATABASE_H
#define MEMORY_DATABASE_H

#include "database.h"

#include <vector>

struct Newsgroup {
    int id{};
    std::string name;
    std::vector<Article> articles;
    int nextArticleId{1};
};

class MemoryDatabase : public Database {
public:
    std::vector<GroupInfo> listNewsgroups() const override;

    bool createNewsgroup(const std::string& name) override;

    bool deleteNewsgroup(int groupId) override;

    std::optional<std::vector<ArticleInfo>> listArticles(int groupId) const override;

    bool createArticle(
        int groupId,
        const std::string& title,
        const std::string& author,
        const std::string& text
    ) override;

    DeleteArticleResult deleteArticle(int groupId, int articleId) override;

    GetArticleResult getArticle(int groupId, int articleId) const override;

private:
    std::vector<Newsgroup> groups;
    int nextGroupId{1};

    Newsgroup* findGroup(int groupId);
    const Newsgroup* findGroup(int groupId) const;
};

#endif