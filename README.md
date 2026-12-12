# mwm

a small X11 tiling wm in C++. dwm gave me ideas for the layout, this is not a fork.

it does the normal stuff: tiling, workspaces, gaps, floating windows, fullscreen, monocle, multiple monitors, keyboard resizing, mouse move/resize, EWMH so panels and pagers do not freak out, and a built-in bar.

## build

only `libX11` and `libXrandr` (plus a C++ compiler and libc). no Xft, no fontconfig, no freetype, no pkg-config dance, so it builds the same on glibc and musl:

```sh
make
make install
```

the binary is a few hundred KB stripped and sits well under 2 MB of RAM at idle.

## run

```sh
#!/bin/sh
picom &
feh --bg-fill ~/wallpaper.jpg &
exec mwm
```

wallpaper tools like `feh` and `xsetroot` keep working: mwm never touches the root pixmap if one is already set, and does not interfere after startup.

## bar

one bar per monitor. `barpos` in `config.hpp` controls it: `0` = off, `1` = top, `2` = bottom. it shows the tags, the layout/mode box, the focused window title, and status on the right. occupied workspaces get a little rectangle indicator on top of the tag name. the mode box labels are `sym_tiled` (`[]=`), `sym_floating` (`><>`), and `sym_monocle` (`[M]`).

status says `mwm` by default. set root `WM_NAME` and that goes away so your own text can take over:

```sh
while true; do
  xsetroot -name "RAM $(free -m | awk 'NR==2{printf "%sM",$3}') | $(date +%H:%M)"
  sleep 5
done &
```

the bar font is configurable with `barfont` in `config.hpp`. it is an X core font name (XLFD), e.g. `"fixed"`, `"6x13"`, `"10x20"`, or `"-misc-fixed-medium-r-normal--13-120-75-75-C-70-iso8859-1"` — not a fontconfig pattern. an empty value or a name the server cannot load falls back to `"fixed"`. because only core fonts are used, there is no fontconfig/freetype init at all, which is a big part of staying small and fast.

## colors

default theme is Catppuccin Mocha, with a different color per role so everything is easy to tell apart at a glance:

* focused window border and selected workspace: mauve `#cba6f7`
* desktop background: base `#1e1e2e`
* bar background: mantle `#181825`
* bar text: text `#cdd6f4`
* unfocused window border: surface2 `#585b70`
* bar accent line: blue `#89b4fa`

change them in `config.hpp` (`col_focus`, `col_unfocus`, `col_bg`, `col_bar_bg`, `col_bar_fg`, `col_bar_selbg`, `col_bar_selfg`, `col_bar_line`), rebuild, restart.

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

edit `config.hpp`, run `make`, restart `mwm`. that is literally it.

## files

* `mwm.cpp` - the whole wm (core, layout, input, EWMH, bar)
* `config.hpp` - the stuff you are actually supposed to edit

## Mirror also at:
>https://codeberg.org/EliBytes/MWM
