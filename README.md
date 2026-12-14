# Chrono Text

A text editor for Linux.

## Building the packages

The Linux packages (`.deb` and `.rpm`) are made in a container from `packaging/`, with podman and nfpm. The first
build makes the builder image, with its own Qt; later builds reuse it.
