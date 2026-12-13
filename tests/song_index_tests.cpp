#include "SongIndex.h"
#include "SearchError.h"

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

int main() {
    assert(normalizeSearchText("  So \n\tWHAT  ") == "so what");
    assert(displayTitle("Example Song, The") == "The Example Song");
    assert(displayTitle("Example Song, Jr.") == "Example Song, Jr.");

    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path root = fs::temp_directory_path() /
                          ("real-book-finder-test-" + std::to_string(suffix));
    fs::create_directories(root);
    {
        std::ofstream(root / "books.csv") << "First Book,first.csv\nSecond Book,second.csv\n";
        std::ofstream(root / "first.csv")
            << "\"Example Song, The\",1,1\n\"Say \"\"Hello\"\"\",2,3\n"
               "\"# A comment\",1,\nFine Romance,4,4\n";
        std::ofstream(root / "second.csv") << "The Example Song,5,\nAnother Song,6,6\n";
    }

    SongIndex index(root);
    const auto matches = index.search("THE   eXaMpLe");
    assert(matches.size() == 2);
    assert(matches[0].title == "The Example Song");
    assert(matches[0].book == "First Book");
    assert(matches[0].firstPage == 1 && matches[0].lastPage == 1);
    assert(matches[1].book == "Second Book");
    assert(matches[1].firstPage == 5 && !matches[1].lastPage);
    assert(index.search("a fine romance").size() == 1);
    assert(index.search("example song").size() == 2);
    const auto range = index.search("say \"hello\"");
    assert(range.size() == 1 && range[0].firstPage == 2 && range[0].lastPage == 3);
    assert(index.search("unknown").empty());
    assert(index.search("comment").empty());
    assert(index.books().size() == 2);
    bool rejected = false;
    try {
        index.search(" \t ");
    } catch (const SearchError&) {
        rejected = true;
    }
    assert(rejected);

    std::ofstream(root / "first.csv") << "Example,12oops,13\n";
    rejected = false;
    try {
        SongIndex invalid(root);
    } catch (const SearchError&) {
        rejected = true;
    }
    assert(rejected);
    std::ofstream(root / "first.csv") << "Example,4,3\n";
    rejected = false;
    try {
        SongIndex invalid(root);
    } catch (const SearchError&) {
        rejected = true;
    }
    assert(rejected);
    std::ofstream(root / "first.csv") << "\"unfinished,1,1\n";
    rejected = false;
    try {
        SongIndex invalid(root);
    } catch (const SearchError&) {
        rejected = true;
    }
    assert(rejected);
    fs::remove(root / "second.csv");
    rejected = false;
    try {
        CsvIndexSource missing(root / "second.csv", "Missing");
        missing.readSongs();
    } catch (const SearchError&) {
        rejected = true;
    }
    assert(rejected);

    fs::remove(root / "first.csv");
    fs::remove(root / "books.csv");
    fs::remove(root);
    std::cout << "All song index tests passed.\n";
}
