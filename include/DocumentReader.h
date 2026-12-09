#ifndef DOCUMENT_READER_H
#define DOCUMENT_READER_H

#include <filesystem>
#include <memory>
#include <string>

class DocumentReader {
public:
    virtual ~DocumentReader() = default;
    virtual int pageCount() const = 0;
    virtual std::string readPage(int pageNumber) = 0;
};

std::unique_ptr<DocumentReader> openPdf(const std::filesystem::path& path);

#endif
