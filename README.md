# Chrono Text

A text editor for Linux, written in C++ with Qt 6 and Scintilla.

Chrono Text colours the text of more than 90 programming and markup languages, and comes with light and dark themes
that you can change in its own Theme Editor. It has tabs and two views side by side, search and replace in files,
column editing, macros, bookmarks, folding, a change history in the margin, and keyboard shortcuts you can set
yourself. Its theme files use a widely used XML format, so existing themes can be imported.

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

## Building the packages

The Linux packages are made in a container from `packaging/`, with podman and nfpm. The first build makes the
builder image, with its own Qt; later builds reuse it.

## License

GNU Affero General Public License, version 3. See [LICENSE](LICENSE).
