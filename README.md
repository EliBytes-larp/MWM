# mwm

a small X11 tiling wm i built for fun in C++. it's not a fork, dwm just gave me ideas for the layout

it does the normal stuff: tiling, workspaces, gaps, floating windows, fullscreen, monocle, multiple monitors, keyboard resizing, mouse move/resize, EWMH so panels and pagers don't freak out, and a built-in bar.

## build

you need `libx11`, `libxrandr`, `libxext`, `libxft` and `libfontconfig` (plus their dev packages).

```sh
make
sudo make clean install
```

## run

```sh
#!/bin/sh
picom &
feh --bg-fill ~/wallpaper.jpg &
exec mwm
```

wallpaper tools like `feh` and `xsetroot` work fine - mwm adopts `_XROOTPMAP_ID` instead of clobbering it.

## bar

one bar per monitor. `barpos` in `config.hpp` controls it: `0` = off, `1` = top, `2` = bottom. it shows the tags, the layout/mode box, the focused window title, and status on the right.

status says `mwm` by default. set root `WM_NAME` and that goes away so your own text can take over:

```sh
while true; do
  xsetroot -name "RAM $(free -m | awk 'NR==2{printf "%sM",$3}') | $(date +%H:%M)"
  sleep 5
done &
```

`barfont` is a fontconfig pattern, so `"monospace:size=10"` or `"JetBrainsMono Nerd Font:size=10"` both work. a blank `barfont` (the default `" "`) instead uses the X server's built-in core font, which avoids initializing fontconfig/freetype at all and keeps idle memory well under 2 MB; set a real pattern if you want a specific font. occupied workspaces get a little rectangle indicator on top of the tag name. the mode box labels are configurable in `config.hpp`: `sym_tiled` (`[]=`), `sym_floating` (`><>`), `sym_monocle` (`[M]`), and optionally `sym_fullscreen` (empty = no special fullscreen label).

## keys

* `Super+Return` - terminal
* `Super+s` - launcher
* `Super+Shift+q` - close window
* `Super+Shift+e` - quit wm
* `Super+Arrow` - focus
* `Super+Shift+Arrow` - swap
* `Super+Alt+Arrow` - resize
* `Super+Ctrl+Arrow` - move (floats tiled windows first)
* `Super+f` - fullscreen
* `Super+space` - toggle float
* `Super+m` - cycle tiled / floating / fullscreen
* `Super+Alt+m` - monocle
* `Super+Tab` - cycle focus
* `Super+b` - toggle bar
* `Super+Alt+Shift+Left/Right` - focus monitor
* `Super+Ctrl+Shift+Left/Right` - move window to monitor
* `Super+1..9` - switch workspace
* `Super+Shift+1..9` - move window to workspace
* left/right-click tag - switch / move window there

## config

edit `config.hpp`, run `make`, restart `mwm`. that's literally it.

## files

* `mwm.cpp` - the whole wm (core, layout, input, EWMH, bar)
* `config.hpp` - the stuff you're actually supposed to edit

## Mirror also at:
>https://codeberg.org/EliBytes/MWM
