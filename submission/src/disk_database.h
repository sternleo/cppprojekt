#ifndef DISK_DATABASE_H
#define DISK_DATABASE_H

#include "database.h"

#include <filesystem>
#include <string>

class DiskDatabase : public Database {
public:
    explicit DiskDatabase(const std::string& rootPath);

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
    std::filesystem::path root;
    std::filesystem::path groupsPath() const;
};

#endif