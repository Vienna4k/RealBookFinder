# Real Book Finder

Real Book Finder is a local C++ console application for musicians who want to find a song
across multiple Real Book indexes without looking through each table of contents by hand.
It searches by song title and reports which indexed books contain a matching title.

The app reads the included CSV indexes directly. It does **not** scan PDF files or require
Poppler, Tesseract, internet access, or a lengthy indexing step.

## Features

- Search all included book indexes at once, ignoring English-letter case.
- Search using a whole title or part of one.
- Match titles whether or not a leading `A`, `An`, or `The` is included.
- Show all matching book indexes, including different editions of Volume I.
- List the indexes available in the catalog.
- Read data from local files, with no music PDFs or sheet music included.

## Requirements

- Windows with MSYS2 installed at `C:\msys64`.
- The MSYS2 UCRT64 C++ compiler. If needed, install it in the **MSYS2 UCRT64** terminal:

  ```bash
  pacman -S mingw-w64-ucrt-x86_64-gcc
  ```

Poppler and Tesseract are no longer needed for this version.

## Build and run

Open PowerShell in the project folder:

```powershell
cd 'C:\path\to\RealBookFinder'
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
.\build.ps1
.\build\RealBookFinder.exe
```

If PowerShell blocks scripts, use `powershell -ExecutionPolicy Bypass -File .\build.ps1`.
Keep the PATH command above in the PowerShell window where you run the executable.
The build script compiles the program and runs the tests.

1. Select **1** to search and enter a title, such as `So What`.
2. Select **2** to see all included book indexes.
3. Select **3** to exit.

Run the app from the project folder so it can find the `catalog` directory. The CSV files
are the stored data; searches read them when the program starts.

## Book and edition notes

- Results identify **indexes**, not files found in a particular PDF folder. An index may
  contain errors or describe a different edition, so check the book itself.
- Page numbers are deliberately omitted: the index's PDF pagination can differ from your
  local PDF. The program does not open PDFs or verify individual results against them.
- `Volume 5.pdf` and `Volume 6.pdf` in the original local collection were labeled by
  **edition**, not volume: their covers identify fifth and sixth editions of Volume I.
  The catalog includes a Volume I bass-clef index and a sixth-edition index separately.
- The included indexes do not cover the separate Dixieland Fake Book in that collection.
- Searches are title-only. Composer searches are not supported. Matching ignores ASCII
  letter case and repeated whitespace, but does not correct spelling or accented letters.

## Data source and license

The unmodified song index CSVs in `catalog` are from
[Music book indices by Adam Spiers](https://github.com/aspiers/book-indices), revision
`9bfa11aa85b60c5f3f6697a9226e1d5692c40643`. They are licensed under
[Creative Commons Attribution-ShareAlike 4.0 International](https://creativecommons.org/licenses/by-sa/4.0/).
`catalog/books.csv` supplies the display names for this application.

The index files contain titles and page references, not musical notation. Respect the
rights of the owners of any PDFs you use; PDFs are ignored by Git.

## Design

`IndexSource` defines a virtual interface, and `CsvIndexSource` implements it. `SongIndex`
loads CSV sources through `IndexSource` pointers, demonstrating inheritance and
polymorphism. The `SearchError` exception class reports invalid input and file errors.

```mermaid
classDiagram
    class IndexSource {
        <<abstract>>
        +readSongs() vector~Song~
    }
    class CsvIndexSource {
        +readSongs() vector~Song~
    }
    class SongIndex {
        +search(query) vector~Song~
        +books() vector~string~
    }
    class SearchError
    IndexSource <|-- CsvIndexSource
    SongIndex ..> IndexSource
    SearchError --|> runtime_error
```

## Tests

The build runs focused tests for case-insensitive search, duplicate titles across books,
CSV quotes, article placement, invalid input, and file errors. Integration tests exercise
the compiled app against the included catalog.

## Future improvements

- Add indexes for more books and verified editions.
- Add fuzzy matching and Unicode-aware case folding.
- Add optional, verified PDF page mappings and a graphical interface.

## Screenshot and project link

Add a screenshot of the running application and the repository link after publishing.
This is a local application and has no deployed web URL.
