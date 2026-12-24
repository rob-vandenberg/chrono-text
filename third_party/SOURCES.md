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

uchardet is the unchanged source of its official release, downloaded on 24 December 2026. Only the build on Windows uses it; on Linux the
program uses the uchardet of the system.

| Library | Version | Downloaded from | SHA-256 of the archive |
|---|---|---|---|
| uchardet | 0.0.8 | https://www.freedesktop.org/software/uchardet/releases/uchardet-0.0.8.tar.xz | e97a60cfc00a1c147a674b097bb1422abd9fa78a2d9ce3f3fdcc2e78a34ac5f0 |

It may be used under the MPL 1.1, the GPL 2.0 or later, or the LGPL 2.1 or later, as each of its files says; the text of the MPL is in
`uchardet/COPYING`.

The fonts in `fonts/cascadia/` are unchanged files from the folder `ttf/static` of the official release, downloaded on 17 December 2026.

| Fonts | Version | Downloaded from | SHA-256 of the archive |
|---|---|---|---|
| Cascadia Code and Cascadia Mono | 2407.24 | https://github.com/microsoft/cascadia-code/releases/download/v2407.24/CascadiaCode-2407.24.zip | e67a68ee3386db63f48b9054bd196ea752bc6a4ebb4df35adce6733da50c8474 |

Their licence is the SIL Open Font License 1.1, in `fonts/cascadia/OFL.txt`.

The fonts in `fonts/source-code-pro/` and `fonts/roboto-mono/` are unchanged files, the regular, bold, italic and bold italic of each, downloaded on 17 December 2026.

| Fonts | Version | Downloaded from | SHA-256 |
|---|---|---|---|
| Source Code Pro | 2.042R-u (upright), 1.062R-i (italic) | https://github.com/adobe-fonts/source-code-pro/releases/download/2.042R-u/1.062R-i/1.026R-vf/TTF-source-code-pro-2.042R-u_1.062R-i.zip, folder `TTF` | archive: 0c85bac90d15c040b82939aa92bc8404420fccc02e37bbcb9c93a7f21abb52c6 |
| Roboto Mono | commit 111eb14e367888c9374da4da0b018e72cf8ac46d of 31 March 2025 | https://github.com/googlefonts/RobotoMono, folder `fonts/ttf` | Regular af0bff7599c3df3831755c16e39b3c496df74b8c8d8a1161b14dc8461be17cb4, Bold a0f16567447311eaf42a35f6c50eb64b911694b42f1b01038e3b7e92c20f131d, Italic 4549325cd2d10938d37d63eba2aaca7c2e16e48322dc767576eab45e512b6ad2, Bold Italic 3ecf35e5e87accc7578b605d1f5f0bc30d88b195d6807bec8a0c57f6aa95c4db |

Their licence is the SIL Open Font License 1.1, in `fonts/source-code-pro/LICENSE.md` and `fonts/roboto-mono/OFL.txt`.
