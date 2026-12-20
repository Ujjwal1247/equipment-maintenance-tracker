# Project Reflection

## What worked well

- **Designing before coding.** Writing the data structures, function list and error codes first meant every module fitted together without redesign.
- **Building bottom-up with tests.** I wrote the date utilities first, then validation, records, reporting, file storage and finally `main.c`. Each module was tested before the next depended on it.
- **Passing today's date as a parameter.** The status logic never reads the clock, so tests give the same result every day, including the boundary cases of exactly 7 and 8 days.
- **Safe file loading.** Loading into a temporary list and replacing the real list only if the whole file is valid means a corrupt file can never destroy existing data.

## Challenges faced

- Setting up a Linux build environment with Google Test, which I solved by using GitHub Codespaces.
- Long pasted files were sometimes corrupted in the browser terminal, which caused a duplicated test file and a missing source file (`undefined reference` linker errors).
- The clean-clone check showed 129 tests instead of 155, because part of one test file had never been added.

## How I resolved them

- I recreated the damaged files in the editor instead of the terminal and checked them with `wc -l` and `grep -c` before building.
- I read the linker message to find which function was undefined, which pointed me to the missing file.
- I added the missing tests and repeated the clean-clone check until it reported all 155 tests passing.

## What I learned

- How to split a C program into modules with headers, and why `main.c` should only control the workflow.
- Using one status-code type and checking every return value instead of ignoring errors.
- Writing positive, negative and boundary tests, and how a boundary test (7 days against 8 days) catches off-by-one mistakes.
- Using a Makefile, Git commits and a clean clone to prove that a project builds on another machine.

## Future improvements

- Sort the report by next due date.
- Edit a record's name and interval.
- Keep a history of past services.
- Make the DUE SOON threshold configurable.
- Use dynamic memory so there is no fixed limit of 100 records.
- Export reports to CSV.