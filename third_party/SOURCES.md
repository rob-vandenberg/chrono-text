# Where the third-party sources come from

Scintilla and Lexilla are unpacked unchanged from the official release archives, downloaded on 14 December 2026. Compare a copy only
with the official release of the same version.

| Library | Version | Downloaded from | SHA-256 of the archive |
|---|---|---|---|
| Scintilla | 5.7.0 | https://www.scintilla.org/scintilla570.tgz | cc9a20bb7ce9fdd8f4ef32a7ba69fa252fcab47f80a149acaa4f5dd597ea1d01 |
| Lexilla | 5.6.0 | https://www.scintilla.org/lexilla560.tgz | 25a093ead6b57eb0babbc0b6726e2b6919b1449441a86c476184ee1d24ecd730 |

Their licence is in `scintilla/License.txt` and `lexilla/License.txt`.

Boost.Regex is the unchanged source of release 1.93.0, downloaded on 15 December 2026. Only its headers are used, without
the rest of Boost (its standalone mode).

| Library | Version | Downloaded from | Commit | SHA-256 of `git archive --format=tar` of that commit |
|---|---|---|---|---|
| Boost.Regex | 1.93.0 | https://github.com/boostorg/regex, tag boost-1.93.0 | a640597d6e118bf76ca2067b629fa1336f58409a | 822158368d20bc8f6872c14f5b861d7be3a92fe4869e5e7c880b511fdfaabeee |

Its licence is the Boost Software License 1.0. The release holds no copy of the text; it is in `packaging/licences/BSL-1.0.txt`.

The fonts in `fonts/cascadia/` are unchanged files from the folder `ttf/static` of the official release, downloaded on 17 December 2026.

| Fonts | Version | Downloaded from | SHA-256 of the archive |
|---|---|---|---|
| Cascadia Code and Cascadia Mono | 2407.24 | https://github.com/microsoft/cascadia-code/releases/download/v2407.24/CascadiaCode-2407.24.zip | e67a68ee3386db63f48b9054bd196ea752bc6a4ebb4df35adce6733da50c8474 |

Their licence is the SIL Open Font License 1.1, in `fonts/cascadia/OFL.txt`.
