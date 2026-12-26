# Agent Rules Index

## Documentation Map

- **README.md** — General project description.
- **docs/index.md** — Document index with project-specific rules.

## Core Rules

- **Hobby-grade project** - Be gentle with advice. Be honest if the code smells.
- **Update docs on code change** - Check any `.md` file when the code changes. README.md and the docs/ rule files must stay in sync with the code.
- **ACT test framework** - Only the user may start the test framework server, ask when needed. You may start a single env test when server is running.
- **RISC-V Instruction Set Manual** - Check every change or addition that touches ISA behaviour against the RISC-V Instruction Set Manual (privileged and unprivileged volumes). If the manual is not available locally, ask the user to download it in ~/Downloads.

## Quick Reference

All detailed coding rules are in the rule files under [docs/](docs/). Key reminders:

- Detect and match existing file coding style
- Run `/usr/bin/clang-format` (project `.clang-format`) on new/modified `.c` and `.h` files when done editing
- Build with PlatformIO (`pio run`) and/or `python3 cmake/run-matrix.py --all` in the consuming project to verify compilation; also run `pio run` in the AVR and SAM projects
- No changelogs, phase markers, or technical decisions in source comments: changelogs belong in git commit messages, "Fase X" markers belong nowhere, and technical decisions belong in the rule files under docs/
- Every `.c` and `.h` file must contain the copyright header with SPDX license identifier
- Every function must have a (possibly 1-line) description of what it does
- Before writing new code, search for existing functionality to prevent code duplication
