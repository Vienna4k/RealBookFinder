#ifndef SONG_INDEX_H
#define SONG_INDEX_H

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

struct Song {
    std::string title;
    std::string book;
    int firstPage;
    std::optional<int> lastPage;
};

class IndexSource {
public:
    virtual ~IndexSource() = default;
    virtual std::vector<Song> readSongs() const = 0;
};

class CsvIndexSource final : public IndexSource {
public:
    CsvIndexSource(std::filesystem::path file, std::string book);
    std::vector<Song> readSongs() const override;

private:
    std::filesystem::path file_;
    std::string book_;
};

class SongIndex {
public:
    explicit SongIndex(const std::filesystem::path& catalogDirectory);
    std::vector<Song> search(const std::string& query) const;
    const std::vector<std::string>& books() const;

private:
    std::vector<Song> songs_;
    std::vector<std::string> books_;
};

std::string normalizeSearchText(const std::string& text);
std::string displayTitle(const std::string& title);

#endif
