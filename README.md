# zoomshot

A simple zoomer/screenshotter app for Linux (works on wl-roots only for now).

## Quick Start

Install [raylib's dependencies](https://github.com/raysan5/raylib/wiki/Working-on-GNU-Linux#dependencies)

For copying the screenshot to the clipboard you'll need `wl-copy` on Wayland or `xclip` on X11.

If CAPTURE_METHOD == CAPTURE_METHOD_PORTAL in config.h, then install additional dependencies:  
Debian: `sudo apt install libx11-dev libglib2.0-dev libportal-dev`  
Fedora: `sudo dnf install libX11-devel glib2-devel libportal-devel`  

```bash
cc -o nob nob.c
./nob
./zoomshot
```
