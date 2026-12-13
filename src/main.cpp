#include "SongIndex.h"
#include "SearchError.h"

#include <windows.h>
#include <io.h>

#include <filesystem>
#include <iostream>
#include <string>

namespace {

std::filesystem::path catalogPath() {
    std::wstring executable(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, executable.data(),
                                            static_cast<DWORD>(executable.size()));
    if (length == 0 || length >= executable.size()) {
        throw SearchError("Cannot determine the application location.");
    }
    executable.resize(length);
    return std::filesystem::path(executable).parent_path().parent_path() / "catalog";
}

void pauseOnLaunchError() {
    DWORD processes[2];
    if (_isatty(_fileno(stdin)) && GetConsoleProcessList(processes, 2) == 1) {
        std::cerr << "Press Enter to close...";
        std::string ignored;
        std::getline(std::cin, ignored);
    }
}

}

int main() {
    try {
        SongIndex catalog(catalogPath());
        std::cout << "========================================\n"
                     "         REAL BOOK FINDER\n"
                     "========================================\n"
                     "Search song titles across the included book indexes.\n"
                     "Index pages refer to the source PDFs and may differ from yours.\n";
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
                            std::cout << "  " << song.title << " | " << song.book
                                      << " | Index PDF page " << song.firstPage;
                            if (song.lastPage && *song.lastPage > song.firstPage) {
                                std::cout << "-" << *song.lastPage;
                            }
                            std::cout << '\n';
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
        pauseOnLaunchError();
        return 1;
    }
}
