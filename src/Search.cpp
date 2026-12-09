#include "LibraryIndex.h"

#include <algorithm>
#include <cctype>

std::string normalizeSearchText(const std::string& text) {
    std::string result;
    bool spacePending = false;
    for (unsigned char c : text) {
        if (std::isspace(c)) {
            spacePending = !result.empty();
        } else {
            if (spacePending) {
                result.push_back(' ');
            }
            result.push_back(static_cast<char>(std::tolower(c)));
            spacePending = false;
        }
    }
    return result;
}

std::vector<SearchMatch> findMatches(const std::filesystem::path& file, int page,
                                     const std::string& text, const std::string& query) {
    const std::string needle = normalizeSearchText(query);
    const std::string haystack = normalizeSearchText(text);
    std::vector<SearchMatch> matches;
    if (needle.empty()) {
        return matches;
    }
    size_t position = 0;
    while ((position = haystack.find(needle, position)) != std::string::npos) {
        const size_t start = position > 55 ? position - 55 : 0;
        const size_t length = std::min(haystack.size() - start, needle.size() + 110);
        matches.push_back({file, page, (start ? "..." : "") + haystack.substr(start, length) +
                                           (start + length < haystack.size() ? "..." : "")});
        position += needle.size();
    }
    return matches;
}
