#include "SongIndex.h"
#include "SearchError.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <fstream>
#include <memory>
#include <utility>

namespace fs = std::filesystem;

namespace {

std::string trim(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}

std::vector<std::string> csvFields(const std::string& line, const fs::path& file,
                                   size_t lineNumber) {
    std::vector<std::string> fields;
    std::string field;
    bool quoted = false;
    bool closed = false;
    for (size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (quoted) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field += '"';
                    ++i;
                } else {
                    quoted = false;
                    closed = true;
                }
            } else {
                field += c;
            }
        } else if (c == ',') {
            fields.push_back(trim(field));
            field.clear();
            closed = false;
        } else if (c == '"' && field.empty() && !closed) {
            quoted = true;
        } else if (closed && std::isspace(static_cast<unsigned char>(c))) {
            continue;
        } else if (closed || c == '"') {
            throw SearchError("Invalid CSV in " + file.u8string() + " at line " +
                              std::to_string(lineNumber));
        } else {
            field += c;
        }
    }
    if (quoted) {
        throw SearchError("Unclosed CSV quote in " + file.u8string() + " at line " +
                          std::to_string(lineNumber));
    }
    fields.push_back(trim(field));
    return fields;
}

std::string nextLine(std::string line, size_t lineNumber) {
    if (lineNumber == 1 && line.compare(0, 3, "\xef\xbb\xbf") == 0) {
        line.erase(0, 3);
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

std::string withoutLeadingArticle(const std::string& text) {
    for (const std::string article : {"the ", "an ", "a "}) {
        if (text.size() > article.size() && text.compare(0, article.size(), article) == 0) {
            return text.substr(article.size());
        }
    }
    return text;
}

int parsePage(const std::string& value, const fs::path& file, size_t lineNumber) {
    int page = 0;
    const auto result = std::from_chars(value.data(), value.data() + value.size(), page);
    if (result.ec != std::errc{} || result.ptr != value.data() + value.size() || page < 1) {
        throw SearchError("Invalid page in " + file.u8string() + " at line " +
                          std::to_string(lineNumber));
    }
    return page;
}

}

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

std::string displayTitle(const std::string& title) {
    const size_t comma = title.rfind(", ");
    if (comma != std::string::npos) {
        const std::string article = title.substr(comma + 2);
        const std::string lower = normalizeSearchText(article);
        if (lower == "a" || lower == "an" || lower == "the") {
            return article + " " + title.substr(0, comma);
        }
    }
    return title;
}

CsvIndexSource::CsvIndexSource(fs::path file, std::string book)
    : file_(std::move(file)), book_(std::move(book)) {}

std::vector<Song> CsvIndexSource::readSongs() const {
    std::ifstream input(file_, std::ios::binary);
    if (!input) {
        throw SearchError("Cannot open song index: " + file_.u8string());
    }
    std::vector<Song> songs;
    std::string line;
    size_t number = 0;
    while (std::getline(input, line)) {
        line = nextLine(std::move(line), ++number);
        if (trim(line).empty()) {
            continue;
        }
        const auto fields = csvFields(line, file_, number);
        if (!fields.empty() && !fields[0].empty() && fields[0][0] == '#') {
            continue;
        }
        if (fields.size() < 2 || fields.size() > 3 || fields[0].empty()) {
            throw SearchError("Invalid song entry in " + file_.u8string() + " at line " +
                              std::to_string(number));
        }
        const int firstPage = parsePage(fields[1], file_, number);
        std::optional<int> lastPage;
        if (fields.size() == 3 && !fields[2].empty()) {
            lastPage = parsePage(fields[2], file_, number);
            if (*lastPage < firstPage) {
                throw SearchError("Invalid page range in " + file_.u8string() + " at line " +
                                  std::to_string(number));
            }
        }
        songs.push_back({displayTitle(fields[0]), book_, firstPage, lastPage});
    }
    if (input.bad()) {
        throw SearchError("Cannot read song index: " + file_.u8string());
    }
    return songs;
}

SongIndex::SongIndex(const fs::path& catalogDirectory) {
    const fs::path manifest = catalogDirectory / "books.csv";
    std::ifstream input(manifest, std::ios::binary);
    if (!input) {
        throw SearchError("Cannot open book catalog: " + manifest.u8string() +
                          ". Keep the catalog folder next to the build folder.");
    }
    std::string line;
    size_t number = 0;
    while (std::getline(input, line)) {
        line = nextLine(std::move(line), ++number);
        if (trim(line).empty()) {
            continue;
        }
        const auto fields = csvFields(line, manifest, number);
        if (fields.size() != 2 || fields[0].empty() || fields[1].empty()) {
            throw SearchError("Invalid book entry in " + manifest.u8string() + " at line " +
                              std::to_string(number));
        }
        std::unique_ptr<IndexSource> source =
            std::make_unique<CsvIndexSource>(catalogDirectory / fs::u8path(fields[1]), fields[0]);
        const auto entries = source->readSongs();
        songs_.insert(songs_.end(), entries.begin(), entries.end());
        books_.push_back(fields[0]);
    }
    if (input.bad()) {
        throw SearchError("Cannot read book catalog: " + manifest.u8string());
    }
    if (books_.empty()) {
        throw SearchError("The book catalog is empty: " + manifest.u8string());
    }
}

std::vector<Song> SongIndex::search(const std::string& query) const {
    const std::string needle = normalizeSearchText(query);
    if (needle.empty()) {
        throw SearchError("Enter a song title or keyword.");
    }
    std::vector<Song> matches;
    const std::string alternateNeedle = withoutLeadingArticle(needle);
    for (const auto& song : songs_) {
        const std::string title = normalizeSearchText(song.title);
        if (title.find(needle) != std::string::npos ||
            withoutLeadingArticle(title).find(alternateNeedle) != std::string::npos) {
            matches.push_back(song);
        }
    }
    std::stable_sort(matches.begin(), matches.end(), [](const Song& left, const Song& right) {
        return normalizeSearchText(left.title) < normalizeSearchText(right.title);
    });
    return matches;
}

const std::vector<std::string>& SongIndex::books() const {
    return books_;
}
