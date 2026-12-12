# mwm

a small X11 tiling wm in C++. dwm gave me ideas for the layout, this is not a fork.

it does the normal stuff: tiling, workspaces, gaps, floating windows, fullscreen, monocle, multiple monitors, keyboard resizing, mouse move/resize, EWMH so panels and pagers do not freak out, and a built-in bar.

## build

`libX11` and `libXrandr` only. for fontconfig-pattern bar fonts (e.g. the default JetBrains Mono setting) build with `USE_XFT=1` to additionally link `libXft`; that trades several MB of RAM (fontconfig) for the font. both builds work the same on glibc and musl:

```sh
make
make install
```

the binary is a few hundred KB stripped. the default build sits well under 2 MB of RAM at idle (~0.5 MB PSS); the `USE_XFT=1` build uses ~10 MB private memory for fontconfig.

## run

```sh
#!/bin/sh
picom &
feh --bg-fill ~/wallpaper.jpg &
exec mwm
```

wallpaper tools like `feh` and `xsetroot` keep working: mwm never touches the root pixmap if one is already set, and does not interfere after startup.

## bar

one bar per monitor. `barpos` in `config.hpp` controls it: `0` = off, `1` = top, `2` = bottom. it shows the tags, the layout/mode box, the focused window title, and status on the right. occupied workspaces get a little rectangle indicator on top of the tag name. the mode box labels are `sym_tiled` (`[#]`), `sym_floating` (`[~]`), and `sym_monocle` (`[=]`).

status says `mwm` by default. set root `WM_NAME` and that goes away so your own text can take over:

```sh
while true; do
  xsetroot -name "RAM $(free -m | awk 'NR==2{printf "%sM",$3}') | $(date +%H:%M)"
  sleep 5
done &
```

the bar font is configurable with `barfont` in `config.hpp`, set to `"JetBrainsMono Nerd Font:style=Bold:size=10"`. the default build is core-fonts-only (well under 2 MB of RAM): a core font name (XLFD) such as `"fixed"`, `"6x13"`, or `"-misc-fixed-medium-r-normal--13-120-75-75-C-70-iso8859-1"` is used as-is, and a fontconfig pattern falls back to `"fixed"`. build with `USE_XFT=1` to render fontconfig patterns (anything with a space or a `:`) through Xft instead, at the cost of several MB for fontconfig. an empty value, or a name that cannot be loaded, falls back to `"fixed"`.

## colors

default theme is Catppuccin Mocha, with a different color per role so everything is easy to tell apart at a glance:

* focused window border: mauve `#cba6f7`
* selected workspace: blue `#89b4fa`
* desktop background: base `#1e1e2e`
* bar background: mantle `#181825`
* bar text: text `#cdd6f4`
* unfocused window border: surface2 `#585b70`
* bar accent line: sapphire `#74c7ec`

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
