# OrganizePictures

OrganizePictures is a simple Qt desktop app for reviewing photos and videos from one folder and copying the files you want to keep into another folder.
It is basic navigation settings so that parent can use it. 
Inspired for teaching parents to archieve photos/videos.

## Features

- Select an input folder and scan it recursively for supported media files.
- Preview photos in the main window.
- Preview videos with play/pause, timeline, volume, and audio output controls.
- Browse the input and output folder structures side by side.
- Copy the currently displayed file to the selected output folder.
- Automatically avoids overwriting existing files by adding a number to duplicate names.
- Navigate with buttons or keyboard shortcuts.

## Supported Files

Images: `bmp`, `gif`, `jpeg`, `jpg`, `png`, `webp`

Videos: `avi`, `m4v`, `mkv`, `mov`, `mp4`, `mpeg`, `mpg`, `webm`, `wmv`

## Keyboard Shortcuts

- `Left Arrow`: show previous file
- `Right Arrow`: show next file
- `Enter`: copy current file
- `Space`: play or pause video

## Build Requirements

- CMake 3.19 or newer
- Qt 6.5 or newer with these modules:
  - Core
  - Widgets
  - Multimedia
  - MultimediaWidgets

## Build

```sh
cmake -S . -B build
cmake --build build
```

Run the generated `OrganizePictures` executable from the build directory.
