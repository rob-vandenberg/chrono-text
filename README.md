# Chrono Text

A text editor for Linux, written in C++ with Qt 6 and Scintilla.

Chrono Text colours the text of more than 90 programming and markup languages, and comes with light and dark themes
that you can change in its own Theme Editor. It has tabs and two views side by side, search and replace in files,
column editing, macros, bookmarks, folding, a change history in the margin, and keyboard shortcuts you can set
yourself. Themes in a widely used XML format can be imported.

## Installing

Download the package for your system from the [Releases](https://github.com/rob-vandenberg/chrono-text/releases) page.

Ubuntu, Debian and other systems that use `.deb` packages:

```bash
sudo apt install ./chrono-text-<version>-amd64.deb
```

Fedora, openSUSE and other systems that use `.rpm` packages:

```bash
sudo dnf install ./chrono-text-<version>-x86_64.rpm
```

On openSUSE, use `sudo zypper install` instead of `sudo dnf install`. After installing, Chrono Text is in the
application menu.

## Building from source

You need CMake 3.16 or newer, a C++20 compiler, Qt 6 with its Widgets, PrintSupport, Svg, Network, DBus, Core5Compat
and LinguistTools modules, and uchardet. Then:

```bash
git clone https://github.com/rob-vandenberg/chrono-text.git
cd chrono-text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCHRONO_TEXT_BUILD_TESTS=OFF
cmake --build build
```

The program is `build/chrono-text`. The Chrono C++ library, which Chrono Text shares with the other Chrono programs,
comes along by itself: CMake downloads it during the first step.

## Building on Windows

Chrono Text also builds and starts on Windows, but it isn't ready for use there: some parts that work with the desktop are
still to be made, and there is no setup. You need Microsoft's C++ compiler (Visual Studio 2022 or newer, or its Build Tools), its
CMake and Ninja, and Qt 6.10 with Qt5Compat for `msvc2022_64`. uchardet comes with the source, in `third_party/uchardet/`; Qt's DBus isn't
needed. In a "x64 Native Tools" prompt:

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCHRONO_TEXT_BUILD_TESTS=OFF -DCMAKE_PREFIX_PATH=C:\Qt\6.10.2\msvc2022_64
cmake --build build
```

## Building the packages

The Linux packages are made in a container from `packaging/`, with podman and nfpm. The first build makes the
builder image, with its own Qt; later builds reuse it.

## License

GNU Affero General Public License, version 3. See [LICENSE](LICENSE).
