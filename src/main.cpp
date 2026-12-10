#include "LibraryIndex.h"
#include "SearchError.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

namespace {

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string value;
    if (!std::getline(std::cin, value)) {
        throw SearchError("Input closed.");
    }
    return value;
}

fs::path chooseFolder(const fs::path& settings) {
    std::string saved;
    std::ifstream input(settings);
    if (input) {
        std::getline(input, saved);
        if (input.bad()) {
            throw SearchError("Cannot read saved folder: " + settings.u8string());
        }
    } else if (fs::exists(settings)) {
        throw SearchError("Cannot open saved folder: " + settings.u8string());
    }
    std::cout << "\nPDF folder";
    if (!saved.empty()) {
        std::cout << " [" << saved << "]";
    }
    std::string value = readLine(": ");
    if (value.empty()) {
        value = saved;
    }
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
        value = value.substr(1, value.size() - 2);
    }
    if (value.empty()) {
        throw SearchError("A PDF folder is required.");
    }
    fs::path folder = fs::absolute(fs::u8path(value)).lexically_normal();
    if (!fs::is_directory(folder)) {
        throw SearchError("Folder does not exist: " + folder.u8string());
    }
    fs::create_directories(settings.parent_path());
    std::ofstream output(settings, std::ios::trunc);
    output << folder.u8string() << '\n';
    output.flush();
    if (!output) {
        throw SearchError("Cannot save folder setting: " + settings.u8string());
    }
    return folder;
}

}

int main() {
    const fs::path data = "data";
    LibraryIndex index(data / "index");
    fs::path folder;
    std::cout << "========================================\n"
                 "         REAL BOOK FINDER\n"
                 "========================================\n"
                 "Search your own local PDF collection.\n"
                 "OCR may miss text, especially handwriting.\n";
    while (std::cin) {
        try {
            if (folder.empty()) {
                folder = chooseFolder(data / "folder.txt");
            }
            std::cout << "\nFolder: " << folder.u8string()
                      << "\n  1. Update / resume index"
                      << "\n  2. Search"
                      << "\n  3. Change PDF folder"
                      << "\n  4. Exit\n";
            const std::string choice = readLine("> ");
            if (choice == "1") {
                std::cout << "Indexing can take a long time. Completed pages are saved; "
                             "press Ctrl+C to stop and resume later.\n";
                index.update(folder, std::cout);
            } else if (choice == "2") {
                index.search(folder, readLine("Song, composer, or keyword: "), std::cout);
            } else if (choice == "3") {
                folder = chooseFolder(data / "folder.txt");
            } else if (choice == "4") {
                std::cout << "Goodbye.\n";
                return 0;
            } else {
                std::cout << "Choose 1, 2, 3, or 4.\n";
            }
        } catch (const std::exception& error) {
            if (!std::cin) {
                std::cout << "\nInput closed. Goodbye.\n";
                return 0;
            }
            std::cerr << "ERROR: " << error.what() << "\n";
        }
    }
    return 0;
}
