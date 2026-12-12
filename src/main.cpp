#include "SongIndex.h"

#include <iostream>
#include <string>

int main() {
    try {
        SongIndex catalog("catalog");
        std::cout << "========================================\n"
                     "         REAL BOOK FINDER\n"
                     "========================================\n"
                     "Search song titles across the included book indexes.\n"
                     "Indexes may differ from your PDF editions.\n";
        std::string choice;
        while (true) {
            std::cout << "\n  1. Search for a song\n"
                         "  2. Show indexed books\n"
                         "  3. Exit\n> ";
            if (!std::getline(std::cin, choice)) {
                break;
            }
            if (choice == "1") {
                std::cout << "Song title or keyword: ";
                std::string query;
                if (!std::getline(std::cin, query)) {
                    break;
                }
                try {
                    const auto matches = catalog.search(query);
                    if (matches.empty()) {
                        std::cout << "No titles found. Try a shorter keyword.\n";
                    } else {
                        for (const auto& song : matches) {
                            std::cout << "  " << song.title << " | " << song.book << '\n';
                        }
                        std::cout << matches.size() << " match(es).\n";
                    }
                } catch (const std::exception& error) {
                    std::cerr << "ERROR: " << error.what() << '\n';
                }
            } else if (choice == "2") {
                for (const auto& book : catalog.books()) {
                    std::cout << "  " << book << '\n';
                }
            } else if (choice == "3") {
                break;
            } else {
                std::cout << "Choose 1, 2, or 3.\n";
            }
        }
        std::cout << "Goodbye.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "ERROR: " << error.what() << '\n';
        return 1;
    }
}
