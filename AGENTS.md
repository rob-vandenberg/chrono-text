# AGENTS.md: guide for AI agents and contributors

**`REQUIREMENTS.md` is the brief. Read it before anything else.**

## 1. Orientation

## 2. Naming

| Context | Form |
|---|---|
| Project name, user-facing text | **Chrono Text** |
| Project identifier, repository name | `chrono-text` |
| Where a name must be one word | `chrono_text` |

## 3. Technology

C++20 and Qt 6, with Scintilla (the text area) and Lexilla (the lexers), built from their unchanged sources in
`third_party/`.

## 4. Golden rules

1. Cleanroom: code is written from the reference program's behaviour only, never from anybody's source code.

## 5. Code conventions
