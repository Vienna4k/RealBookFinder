# Real Book Finder

Real Book Finder is a local C++ console application that helps musicians search their own
PDF music books without opening each volume separately. Search for a song, composer, or
other phrase and see matching PDF files, PDF page numbers, and surrounding text.

The app uses Poppler to read PDFs and Tesseract OCR for pages without a usable text layer.
It stores a local, resumable index so that later searches do not have to scan every page.

## Features

- Search all PDFs in a folder and its subfolders.
- Match English letters without regard to case and treat repeated whitespace as a space.
- Read searchable PDF text and use OCR for mostly image-only pages.
- Resume interrupted indexing and reindex files that have changed.
- Keep PDFs and extracted text on your computer; no internet service is used.

## Requirements

- Windows, with MSYS2 installed at `C:\msys64`.
- MSYS2 UCRT64 C++ compiler, Poppler, Tesseract, and English OCR data.
- Your own legally obtained PDF files. No music books are included with the project.

In the **MSYS2 UCRT64** terminal, install the dependencies:

```bash
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-poppler mingw-w64-ucrt-x86_64-tesseract-ocr mingw-w64-ucrt-x86_64-tesseract-data-eng
```

The build is configured for the `C:\msys64\ucrt64` installation. If Tesseract's data is
elsewhere, set `TESSDATA_PREFIX` to the directory containing `eng.traineddata`.

## Build and run

Open PowerShell in the project folder:

```powershell
cd 'D:\VSCodeProjects\C++Projects\RealBookFinder'
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
.\build.ps1
.\build\RealBookFinder.exe
```

If PowerShell blocks scripts, run `powershell -ExecutionPolicy Bypass -File .\build.ps1`,
then run the executable in a PowerShell window where the PATH command above has been run.
The build script compiles the app and runs its focused tests.

1. Enter the full path to your folder of PDFs. Press Enter to reuse the saved folder later.
2. Select **1** to build or resume the index. The first scan of large scanned books can
   take a long time. Press Ctrl+C to stop; completed pages are saved for the next update.
3. Select **2** and enter a title, composer, or keyword. Results show the PDF page number,
   which may differ from the page number printed in the book.
4. Choose **3** to switch folders, or **4** to exit. Update the index after adding or
   changing files. A search reports files that are missing an index or only partly indexed.

The `data` folder in the working directory contains the saved folder and extracted page
text. It is ignored by Git because indexes may contain copyrighted or private material.
Do not upload your PDFs or generated indexes.

## Important limitations

- OCR is not perfect. Handwritten music, staff lines, low-quality scans, and unusual fonts
  can prevent a title or composer from being recognized. A missing result does **not** prove
  a song is absent. Composer results are possible only when the name is present and
  recognizable on a page; the app does not infer a song's composer.
- A page with a substantial embedded text layer is searched using that text; image-only
  text on such a mixed page may be missed. Other pages are rendered and processed with OCR.
- Searches are exact phrases after ASCII case and whitespace normalization; OCR mistakes,
  punctuation, accented-letter case differences, or alternate composer names can prevent
  matches. Try a shorter keyword when needed.
- An index is tied to a file's path, size, and modification time. Replacing a file without
  changing its size or timestamp can leave its index out of date.

## Design

`DocumentReader` defines the virtual interface for reading pages. `PdfReader` implements
it with Poppler and Tesseract, and the indexing code uses the reader polymorphically.
`SearchError` provides application-specific exception handling. `LibraryIndex` persists
page text and performs searches.

```mermaid
classDiagram
    class DocumentReader {
        <<abstract>>
        +pageCount() int
        +readPage(pageNumber) string
    }
    class PdfReader {
        +pageCount() int
        +readPage(pageNumber) string
    }
    class LibraryIndex {
        +update(folder)
        +search(folder, query)
    }
    class SearchError
    DocumentReader <|-- PdfReader
    LibraryIndex ..> DocumentReader
    SearchError --|> runtime_error
```

## Tests

The build runs unit tests for case-insensitive matching, multiple results, partial-index
resume, interrupted-record recovery, stale files, and invalid searches. It also generates
a small original PDF and checks the compiled application end to end. No copyrighted music
is used in the automated tests.

## Future improvements

- Improve recognition of handwritten composer names and musical notation.
- Add fuzzy matching and Unicode-aware case folding.
- Add a graphical interface, searchable result navigation, and OCR progress estimates.

## Screenshot and project link

Add a screenshot of your own running application and the GitHub repository link here after
publishing. This is a local application; it does not have a deployed web URL.
