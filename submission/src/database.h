#ifndef DATABASE_H
#define DATABASE_H

#include <optional>
#include <string>
#include <vector>

struct Article {
    int id{};
    std::string title;
    std::string author;
    std::string text;
};

struct GroupInfo {
    int id{};
    std::string name;
};

struct ArticleInfo {
    int id{};
    std::string title;
};

class Database {
public:
    enum class DeleteArticleResult {
        OK,
        NO_GROUP,
        NO_ARTICLE
    };

    enum class GetArticleResultType {
        OK,
        NO_GROUP,
        NO_ARTICLE
    };

    struct GetArticleResult {
        GetArticleResultType type;
        Article article;
    };

    virtual ~Database() = default;

    virtual std::vector<GroupInfo> listNewsgroups() const = 0;

    virtual bool createNewsgroup(const std::string& name) = 0;

    virtual bool deleteNewsgroup(int groupId) = 0;

    virtual std::optional<std::vector<ArticleInfo>> listArticles(int groupId) const = 0;

    virtual bool createArticle(
        int groupId,
        const std::string& title,
        const std::string& author,
        const std::string& text
    ) = 0;

    virtual DeleteArticleResult deleteArticle(int groupId, int articleId) = 0;

    virtual GetArticleResult getArticle(int groupId, int articleId) const = 0;
};

#endif