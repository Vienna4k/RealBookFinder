#include "DocumentReader.h"
#include "LibraryIndex.h"
#include "SearchError.h"

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>

namespace fs = std::filesystem;

namespace {

int reads = 0;
bool failThirdPage = true;

class TestReader final : public DocumentReader {
public:
    int pageCount() const override { return 3; }
    std::string readPage(int page) override {
        ++reads;
        if (page == 3 && failThirdPage) {
            failThirdPage = false;
            throw SearchError("Simulated interruption");
        }
        if (page == 1) return "So\nWhat - Miles Davis";
        if (page == 2) return "Another SONG by MILES DAVIS";
        return "Final page";
    }
};

}

std::unique_ptr<DocumentReader> openPdf(const fs::path&) {
    return std::make_unique<TestReader>();
}

int main() {
    assert(normalizeSearchText("  So \n\tWHAT  ") == "so what");
    assert(findMatches("book.pdf", 4, "SO\nWHAT and so what", "So What").size() == 2);
    assert(findMatches("book.pdf", 4, "anything", "   ").empty());
    assert(findMatches("book.pdf", 4, "not a match", "Miles").empty());

    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path root = fs::temp_directory_path() / ("real-book-finder-test-" + std::to_string(suffix));
    const fs::path books = root / "books";
    const fs::path data = root / "index";
    fs::create_directories(books / "nested");
    const fs::path pdf = books / "nested" / "sample.PDF";
    std::ofstream(pdf) << "fixture";
    LibraryIndex index(data);
    std::ostringstream first;
    index.update(books, first);
    assert(first.str().find("Simulated interruption") != std::string::npos);
    assert(reads == 3);

    std::ostringstream partial;
    index.search(books, "miles davis", partial);
    assert(partial.str().find("Partial index") != std::string::npos);
    assert(partial.str().find("2 match(es)") != std::string::npos);
    assert(partial.str().find("PDF page 1") != std::string::npos);
    assert(partial.str().find("PDF page 2") != std::string::npos);

    std::ostringstream resumed;
    index.update(books, resumed);
    assert(reads == 4);
    assert(resumed.str().find("2/3 pages indexed") != std::string::npos);

    const fs::path cache = fs::directory_iterator(data)->path();
    std::ofstream(cache, std::ios::binary | std::ios::app) << "20\nincomplete";
    std::ostringstream recovered;
    index.update(books, recovered);
    assert(recovered.str().find("Recovering") != std::string::npos);
    assert(reads == 4);

    std::ofstream(pdf, std::ios::app) << " changed";
    std::ostringstream stale;
    index.search(books, "Miles", stale);
    assert(stale.str().find("Not indexed or changed") != std::string::npos);
    std::ostringstream rebuilt;
    index.update(books, rebuilt);
    assert(reads == 7);
    assert(rebuilt.str().find("0/3 pages indexed") != std::string::npos);

    bool rejected = false;
    try {
        std::ostringstream output;
        index.search(books, " \t ", output);
    } catch (const SearchError&) {
        rejected = true;
    }
    assert(rejected);
    fs::remove_all(root);
    std::cout << "All index and search tests passed.\n";
}
