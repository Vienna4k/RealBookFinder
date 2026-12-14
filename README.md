# Real Book Finder

A C++ console app that searches song titles across Real Book Volumes I–VI. Results include
the book and its source PDF page. Searches are case-insensitive and work offline.

Page numbers may differ in your own PDF edition. The app searches included indexes; it
does not scan PDFs or search composers.

## Run

Open `build\RealBookFinder.exe`, or build it first:

1. Install the MSYS2 UCRT64 compiler if needed:
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc
   ```
2. In PowerShell, open the project folder and run:
   ```powershell
   .\build.ps1
   .\build\RealBookFinder.exe
   ```

The build also runs the tests. Keep the `build` and `catalog` folders in the project
folder. If PowerShell blocks scripts, use `powershell -ExecutionPolicy Bypass -File .\build.ps1`.

## Design and credits

`CsvIndexSource` inherits from `IndexSource` and uses virtual functions. `SearchError`
handles errors, and the CSV files store the song indexes.

Indexes by [Adam Spiers](https://github.com/aspiers/book-indices)

## Screenshot

![Real Book Finder in Use](Example.png)