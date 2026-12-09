#ifndef LIBRARY_INDEX_H
#define LIBRARY_INDEX_H

#include <filesystem>
#include <iosfwd>
#include <string>
#include <vector>

struct SearchMatch {
    std::filesystem::path file;
    int page;
    std::string excerpt;
};

std::string normalizeSearchText(const std::string& text);
std::vector<SearchMatch> findMatches(const std::filesystem::path& file, int page,
                                     const std::string& text, const std::string& query);

class LibraryIndex {
public:
    explicit LibraryIndex(std::filesystem::path dataDirectory);
    void update(const std::filesystem::path& folder, std::ostream& out);
    void search(const std::filesystem::path& folder, const std::string& query,
                std::ostream& out) const;

private:
    std::filesystem::path dataDirectory_;
};

#endif
