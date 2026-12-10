#include "LibraryIndex.h"
#include "DocumentReader.h"
#include "SearchError.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace fs = std::filesystem;

namespace {

constexpr std::uintmax_t maxPageBytes = 16 * 1024 * 1024;
const std::string cacheVersion = "REALBOOK_INDEX_1";

std::vector<fs::path> pdfFiles(const fs::path& folder) {
    if (!fs::is_directory(folder)) {
        throw SearchError("Not a readable directory: " + folder.u8string());
    }
    std::vector<fs::path> files;
    for (const auto& entry : fs::recursive_directory_iterator(folder)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        std::string extension = entry.path().extension().u8string();
        std::transform(extension.begin(), extension.end(), extension.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (extension == ".pdf") {
            files.push_back(fs::absolute(entry.path()).lexically_normal());
        }
    }
    std::sort(files.begin(), files.end());
    return files;
}

fs::path cachePath(const fs::path& directory, const fs::path& pdf) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (unsigned char c : pdf.u8string()) {
        hash ^= c;
        hash *= 1099511628211ULL;
    }
    std::ostringstream name;
    name << std::hex << hash << ".index";
    return directory / name.str();
}

struct Cache {
    bool current = false;
    bool incompleteRecord = false;
    int totalPages = 0;
    std::uintmax_t validBytes = 0;
    std::vector<std::string> pages;
};

Cache loadCache(const fs::path& index, const fs::path& pdf) {
    Cache cache;
    if (!fs::exists(index)) {
        return cache;
    }
    std::ifstream input(index, std::ios::binary);
    if (!input) {
        throw SearchError("Cannot read index: " + index.u8string());
    }
    std::string version;
    std::string source;
    std::string metadata;
    if (!std::getline(input, version) || !std::getline(input, source) ||
        !std::getline(input, metadata) || version != cacheVersion) {
        throw SearchError("Invalid index file: " + index.u8string());
    }
    if (source != pdf.u8string()) {
        throw SearchError("Index path collision; move or remove this index: " + index.u8string());
    }
    std::uintmax_t size = 0;
    long long modified = 0;
    std::istringstream meta(metadata);
    if (!(meta >> size >> modified >> cache.totalPages) || cache.totalPages < 0) {
        throw SearchError("Invalid index metadata: " + index.u8string());
    }
    if (size != fs::file_size(pdf) ||
        modified != static_cast<long long>(fs::last_write_time(pdf).time_since_epoch().count())) {
        return cache;
    }
    cache.current = true;
    cache.validBytes = static_cast<std::uintmax_t>(input.tellg());
    while (input.peek() != std::char_traits<char>::eof()) {
        std::string lengthLine;
        std::uintmax_t length = 0;
        if (!std::getline(input, lengthLine)) {
            cache.incompleteRecord = true;
            break;
        }
        std::istringstream lengthStream(lengthLine);
        char extra;
        if (!(lengthStream >> length) || (lengthStream >> extra) || length > maxPageBytes ||
            cache.pages.size() >= static_cast<size_t>(cache.totalPages)) {
            cache.incompleteRecord = true;
            break;
        }
        std::string text(static_cast<size_t>(length), '\0');
        if (!input.read(text.data(), static_cast<std::streamsize>(length)) ||
            input.get() != '\n') {
            cache.incompleteRecord = true;
            break;
        }
        cache.pages.push_back(std::move(text));
        cache.validBytes = static_cast<std::uintmax_t>(input.tellg());
    }
    if (input.bad()) {
        throw SearchError("Error reading index: " + index.u8string());
    }
    return cache;
}

void startCache(const fs::path& index, const fs::path& pdf, int totalPages) {
    std::ofstream out(index, std::ios::binary | std::ios::trunc);
    if (!out) {
        throw SearchError("Cannot create index: " + index.u8string());
    }
    out << cacheVersion << '\n' << pdf.u8string() << '\n' << fs::file_size(pdf) << ' '
        << static_cast<long long>(fs::last_write_time(pdf).time_since_epoch().count()) << ' '
        << totalPages << '\n';
    out.flush();
    if (!out) {
        throw SearchError("Cannot write index header: " + index.u8string());
    }
}

void appendPage(const fs::path& index, const std::string& text) {
    if (text.size() > maxPageBytes) {
        throw SearchError("Extracted page is too large to index: " + index.u8string());
    }
    std::ofstream out(index, std::ios::binary | std::ios::app);
    if (!out) {
        throw SearchError("Cannot update index: " + index.u8string());
    }
    out << text.size() << '\n';
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    out.put('\n');
    out.flush();
    if (!out) {
        throw SearchError("Cannot save page to index: " + index.u8string());
    }
}

}

LibraryIndex::LibraryIndex(fs::path dataDirectory) : dataDirectory_(std::move(dataDirectory)) {}

void LibraryIndex::update(const fs::path& folder, std::ostream& out) {
    const auto files = pdfFiles(folder);
    if (files.empty()) {
        out << "No PDF files found in this folder.\n";
        return;
    }
    fs::create_directories(dataDirectory_);
    int errors = 0;
    for (const auto& file : files) {
        try {
            const auto index = cachePath(dataDirectory_, file);
            Cache cache = loadCache(index, file);
            auto reader = openPdf(file);
            if (!cache.current || cache.totalPages != reader->pageCount()) {
                startCache(index, file, reader->pageCount());
                cache = Cache{};
                cache.totalPages = reader->pageCount();
            } else if (cache.incompleteRecord) {
                out << "Recovering an interrupted index for " << file.filename().u8string()
                    << ".\n";
                fs::resize_file(index, cache.validBytes);
            }
            out << "\n" << file.filename().u8string() << ": " << cache.pages.size() << "/"
                << cache.totalPages << " pages indexed.\n";
            for (int page = static_cast<int>(cache.pages.size()) + 1;
                 page <= cache.totalPages; ++page) {
                const std::string text = reader->readPage(page);
                appendPage(index, text);
                out << "\r  Indexed page " << page << "/" << cache.totalPages << std::flush;
            }
            out << "\n";
        } catch (const std::exception& error) {
            ++errors;
            out << "\nERROR indexing " << file.u8string() << ": " << error.what() << "\n";
        }
    }
    out << "\nIndexing finished";
    if (errors) {
        out << " with " << errors << " file error(s); fix them and update again";
    }
    out << ".\n";
}

void LibraryIndex::search(const fs::path& folder, const std::string& query,
                          std::ostream& out) const {
    if (normalizeSearchText(query).empty()) {
        throw SearchError("Enter a search term containing at least one non-space character.");
    }
    const auto files = pdfFiles(folder);
    if (files.empty()) {
        out << "No PDF files found in this folder.\n";
        return;
    }
    size_t matches = 0;
    int incomplete = 0;
    for (const auto& file : files) {
        try {
            const Cache cache = loadCache(cachePath(dataDirectory_, file), file);
            if (!cache.current) {
                ++incomplete;
                out << "Not indexed or changed: " << file.filename().u8string() << "\n";
                continue;
            }
            if (cache.incompleteRecord || cache.pages.size() != static_cast<size_t>(cache.totalPages)) {
                ++incomplete;
                out << "Partial index: " << file.filename().u8string() << " ("
                    << cache.pages.size() << "/" << cache.totalPages << " pages)\n";
            }
            for (size_t i = 0; i < cache.pages.size(); ++i) {
                for (const auto& result : findMatches(file, static_cast<int>(i + 1),
                                                       cache.pages[i], query)) {
                    ++matches;
                    out << "\n" << result.file.u8string() << " | PDF page " << result.page
                        << "\n  " << result.excerpt << "\n";
                }
            }
        } catch (const std::exception& error) {
            ++incomplete;
            out << "ERROR searching " << file.u8string() << ": " << error.what() << "\n";
        }
    }
    out << "\n" << matches << " match(es)";
    if (incomplete) {
        out << "; " << incomplete << " file(s) need indexing or attention";
    }
    out << ".\n";
}
