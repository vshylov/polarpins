# Security

Please report a security problem privately: open the **Security** tab of this repository and choose
**Report a vulnerability**. Do not open a public issue. Only the latest release gets fixes.

The parts that read files from elsewhere matter most:

- pictures, which the Windows Imaging Component of Windows reads (`src/render/image_codec.cpp`);
- backups, which are Zip archives (`src/core/zip_format.cpp`, `src/core/inflate.cpp` and
  `src/app/backup_archive.cpp`);
- language files and profiles (`src/core/ini_document.cpp`).

`tools/fuzz.ps1` feeds made-up backups, profiles and language files to this code, under
AddressSanitizer ([tests/README.md](tests/README.md#fuzzing)).

The program file asks Windows for Control Flow Guard and shadow stacks, and loads the libraries
that it needs from System32 only, never from the folder that it lies in.

Polar Pins has no code that uses the network. The help window shows only pages that are built into
the program, and opens links to other sites in the default browser.
