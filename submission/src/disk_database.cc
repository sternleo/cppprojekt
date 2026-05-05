#include "disk_database.h"

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace fs = std::filesystem;

namespace {

int readIntFile(const fs::path& path) {
    std::ifstream in(path);

    if (!in) {
        throw std::runtime_error("Could not read file: " + path.string());
    }

    int value;
    in >> value;

    if (!in) {
        throw std::runtime_error("Invalid file: " + path.string());
    }

    return value;
}

void writeIntFile(const fs::path& path, int value) {
    std::ofstream out(path);

    if (!out) {
        throw std::runtime_error("Could not write file: " + path.string());
    }

    out << value << '\n';
}

std::string readWholeFile(const fs::path& path) {
    std::ifstream in(path);

    if (!in) {
        throw std::runtime_error("Could not read file: " + path.string());
    }

    std::string result;
    std::getline(in, result, '\0');

    return result;
}

void writeWholeFile(const fs::path& path, const std::string& value) {
    std::ofstream out(path);

    if (!out) {
        throw std::runtime_error("Could not write file: " + path.string());
    }

    out << value;
}

void writeString(std::ostream& out, const std::string& value) {
    out << value.size() << '\n';
    out << value << '\n';
}

std::string readString(std::istream& in) {
    std::size_t size;

    in >> size;

    if (!in) {
        throw std::runtime_error("Invalid string size");
    }

    in.get();

    std::string value(size, '\0');
    in.read(&value[0], static_cast<std::streamsize>(size));

    if (!in) {
        throw std::runtime_error("Invalid string content");
    }

    in.get();

    return value;
}

void writeArticleFile(const fs::path& path, const Article& article) {
    std::ofstream out(path);

    if (!out) {
        throw std::runtime_error("Could not write article file: " + path.string());
    }

    writeString(out, article.title);
    writeString(out, article.author);
    writeString(out, article.text);
}

Article readArticleFile(const fs::path& path, int articleId) {
    std::ifstream in(path);

    if (!in) {
        throw std::runtime_error("Could not read article file: " + path.string());
    }

    Article article;
    article.id = articleId;
    article.title = readString(in);
    article.author = readString(in);
    article.text = readString(in);

    return article;
}

bool isDirectoryWithNumericName(const fs::directory_entry& entry) {
    if (!entry.is_directory()) {
        return false;
    }

    std::string name = entry.path().filename().string();

    if (name.empty()) {
        return false;
    }

    for (char ch : name) {
        if (ch < '0' || ch > '9') {
            return false;
        }
    }

    return true;
}

bool isFileWithNumericStem(const fs::directory_entry& entry) {
    if (!entry.is_regular_file()) {
        return false;
    }

    if (entry.path().extension() != ".txt") {
        return false;
    }

    std::string stem = entry.path().stem().string();

    if (stem.empty()) {
        return false;
    }

    for (char ch : stem) {
        if (ch < '0' || ch > '9') {
            return false;
        }
    }

    return true;
}

} // namespace

DiskDatabase::DiskDatabase(const std::string& rootPath)
    : root(rootPath) {
    fs::create_directories(groupsPath());

    fs::path metaPath = root / "meta.txt";

    if (!fs::exists(metaPath)) {
        writeIntFile(metaPath, 1);
    }
}

fs::path DiskDatabase::groupsPath() const {
    return root / "groups";
}

std::vector<GroupInfo> DiskDatabase::listNewsgroups() const {
    std::vector<GroupInfo> result;

    if (!fs::exists(groupsPath())) {
        return result;
    }

    for (const auto& entry : fs::directory_iterator(groupsPath())) {
        if (!isDirectoryWithNumericName(entry)) {
            continue;
        }

        int id = std::stoi(entry.path().filename().string());
        fs::path namePath = entry.path() / "name.txt";

        if (!fs::exists(namePath)) {
            continue;
        }

        std::string name = readWholeFile(namePath);
        result.push_back({id, name});
    }

    std::sort(result.begin(), result.end(),
        [](const GroupInfo& a, const GroupInfo& b) {
            return a.id < b.id;
        });

    return result;
}

bool DiskDatabase::createNewsgroup(const std::string& name) {
    for (const auto& group : listNewsgroups()) {
        if (group.name == name) {
            return false;
        }
    }

    fs::path rootMetaPath = root / "meta.txt";
    int groupId = readIntFile(rootMetaPath);

    fs::path groupPath = groupsPath() / std::to_string(groupId);
    fs::create_directories(groupPath / "articles");

    writeWholeFile(groupPath / "name.txt", name);
    writeIntFile(groupPath / "meta.txt", 1);

    writeIntFile(rootMetaPath, groupId + 1);

    return true;
}

bool DiskDatabase::deleteNewsgroup(int groupId) {
    fs::path groupPath = groupsPath() / std::to_string(groupId);

    if (!fs::exists(groupPath) || !fs::is_directory(groupPath)) {
        return false;
    }

    fs::remove_all(groupPath);
    return true;
}

std::optional<std::vector<ArticleInfo>> DiskDatabase::listArticles(int groupId) const {
    fs::path groupPath = groupsPath() / std::to_string(groupId);

    if (!fs::exists(groupPath) || !fs::is_directory(groupPath)) {
        return std::nullopt;
    }

    fs::path articlesPath = groupPath / "articles";

    std::vector<ArticleInfo> result;

    if (!fs::exists(articlesPath)) {
        return result;
    }

    for (const auto& entry : fs::directory_iterator(articlesPath)) {
        if (!isFileWithNumericStem(entry)) {
            continue;
        }

        int articleId = std::stoi(entry.path().stem().string());
        Article article = readArticleFile(entry.path(), articleId);

        result.push_back({article.id, article.title});
    }

    std::sort(result.begin(), result.end(),
        [](const ArticleInfo& a, const ArticleInfo& b) {
            return a.id < b.id;
        });

    return result;
}

bool DiskDatabase::createArticle(
    int groupId,
    const std::string& title,
    const std::string& author,
    const std::string& text
) {
    fs::path groupPath = groupsPath() / std::to_string(groupId);

    if (!fs::exists(groupPath) || !fs::is_directory(groupPath)) {
        return false;
    }

    fs::path metaPath = groupPath / "meta.txt";
    int articleId = readIntFile(metaPath);

    Article article;
    article.id = articleId;
    article.title = title;
    article.author = author;
    article.text = text;

    fs::path articlePath = groupPath / "articles" / (std::to_string(articleId) + ".txt");
    writeArticleFile(articlePath, article);

    writeIntFile(metaPath, articleId + 1);

    return true;
}

Database::DeleteArticleResult DiskDatabase::deleteArticle(int groupId, int articleId) {
    fs::path groupPath = groupsPath() / std::to_string(groupId);

    if (!fs::exists(groupPath) || !fs::is_directory(groupPath)) {
        return DeleteArticleResult::NO_GROUP;
    }

    fs::path articlePath = groupPath / "articles" / (std::to_string(articleId) + ".txt");

    if (!fs::exists(articlePath) || !fs::is_regular_file(articlePath)) {
        return DeleteArticleResult::NO_ARTICLE;
    }

    fs::remove(articlePath);

    return DeleteArticleResult::OK;
}

Database::GetArticleResult DiskDatabase::getArticle(int groupId, int articleId) const {
    fs::path groupPath = groupsPath() / std::to_string(groupId);

    if (!fs::exists(groupPath) || !fs::is_directory(groupPath)) {
        return {GetArticleResultType::NO_GROUP, {}};
    }

    fs::path articlePath = groupPath / "articles" / (std::to_string(articleId) + ".txt");

    if (!fs::exists(articlePath) || !fs::is_regular_file(articlePath)) {
        return {GetArticleResultType::NO_ARTICLE, {}};
    }

    Article article = readArticleFile(articlePath, articleId);

    return {GetArticleResultType::OK, article};
}