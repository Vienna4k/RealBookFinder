#include "DocumentReader.h"
#include "SearchError.h"

#include <poppler-document.h>
#include <poppler-image.h>
#include <poppler-page.h>
#include <poppler-page-renderer.h>
#include <tesseract/baseapi.h>

#include <cctype>
#include <cstdlib>
#include <memory>
#include <string>

namespace {

class PdfReader final : public DocumentReader {
public:
    explicit PdfReader(const std::filesystem::path& path)
        : path_(path), document_(poppler::document::load_from_file(path.u8string())) {
        if (!document_ || document_->is_locked()) {
            throw SearchError("Cannot open PDF (it may be damaged or password-protected): " +
                              path_.u8string());
        }
    }

    int pageCount() const override {
        return document_->pages();
    }

    std::string readPage(int pageNumber) override {
        std::unique_ptr<poppler::page> page(document_->create_page(pageNumber - 1));
        if (!page) {
            throw SearchError("Cannot read page " + std::to_string(pageNumber) + " of " +
                              path_.u8string());
        }
        const auto bytes = page->text().to_utf8();
        std::string embedded(bytes.begin(), bytes.end());
        size_t visible = 0;
        for (unsigned char c : embedded) {
            if (!std::isspace(c)) {
                ++visible;
            }
        }
        if (visible >= 20) {
            return embedded;
        }

        if (!ocr_) {
            ocr_ = std::make_unique<tesseract::TessBaseAPI>();
            const char* dataDirectory = std::getenv("TESSDATA_PREFIX");
            if (!dataDirectory || !*dataDirectory) {
                dataDirectory = "C:\\msys64\\ucrt64\\share\\tessdata";
            }
            if (ocr_->Init(dataDirectory, "eng") != 0) {
                throw SearchError("Cannot initialize Tesseract English data. Check the Poppler "
                                  "and Tesseract installation instructions.");
            }
            ocr_->SetPageSegMode(tesseract::PSM_SPARSE_TEXT);
        }
        poppler::page_renderer renderer;
        renderer.set_image_format(poppler::image::format_gray8);
        auto image = renderer.render_page(page.get(), 150, 150);
        if (!image.is_valid() || image.format() != poppler::image::format_gray8) {
            throw SearchError("Cannot render page " + std::to_string(pageNumber) + " of " +
                              path_.u8string());
        }
        ocr_->SetImage(reinterpret_cast<const unsigned char*>(image.const_data()), image.width(),
                       image.height(), 1, image.bytes_per_row());
        ocr_->SetSourceResolution(150);
        if (ocr_->Recognize(nullptr) != 0) {
            throw SearchError("OCR failed on page " + std::to_string(pageNumber) + " of " +
                              path_.u8string());
        }
        std::unique_ptr<char[]> recognized(ocr_->GetUTF8Text());
        if (!recognized) {
            throw SearchError("Cannot retrieve OCR text for page " + std::to_string(pageNumber) +
                              " of " + path_.u8string());
        }
        return embedded + "\n" + recognized.get();
    }

private:
    std::filesystem::path path_;
    std::unique_ptr<poppler::document> document_;
    std::unique_ptr<tesseract::TessBaseAPI> ocr_;
};

}

std::unique_ptr<DocumentReader> openPdf(const std::filesystem::path& path) {
    return std::make_unique<PdfReader>(path);
}
