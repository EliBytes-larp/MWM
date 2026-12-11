#pragma once

// this is the config for mwm. youll probably need this to rice ur desktop lol :) (i tried my best to be explanatory)

#include <X11/X.h>
#include <X11/keysym.h>
#include <X11/XF86keysym.h>

// Layout: borders and gaps (in pixels)
static const unsigned int borderpx = 2;
static const unsigned int gapin    = 8; // space between tiled windows (split per side)
static const unsigned int gapout   = 4; // space between windows and workarea edge
static const int smartgaps         = 1; // 1 = hide gaps with a single tiled window

// Colors: borders and root background
static const char col_unfocus[] = "#504945";
static const char col_focus[]   = "#d79921";
static const char col_bg[]      = "#282828"; // "" leaves root background untouched

// Status bar
static const int barpos          = 1;          // 0 = none, 1 = top, 2 = bottom
static const int barheight       = 0;          // 0 = auto (font height + 2 * barpad)
static const int barpad          = 1;          // vertical text padding when barheight == 0
static const int barlineheight   = 1;          // divider line thickness under the bar (0 = none)
static const char barfont[]      = "monospace:size=10";         // fontconfig pattern, e.g. "monospace:size=10"; "" = monospace
static const char col_bar_bg[]   = "#1d2021";
static const char col_bar_fg[]   = "#d5c4a4"; // normal text (tags, layout, title, status)
static const char col_bar_selbg[]= "#d79921"; // active tag/mode background
static const char col_bar_selfg[]= "#282828"; // text on top of col_bar_selbg
static const char col_bar_line[] = "#d79921"; // divider line color

// Workspaces, movement, and floating windows
static const int nworkspaces = 9; // matches number keys 1-9 below
static const int movepx      = 32;
static const double resizestep = 0.08; // fraction of neighbour taken per resize step
static const double floatfrac  = 0.40; // default floating size as fraction of workarea
static const int minsize     = 1;    // min width/height (px) for keyboard resize
static const FloatingPlacement floatingPlacement = FloatingPlacement::KeepPosition; // KeepPosition, Cascade, Center
static const int cascadeBaseX = 32;
static const int cascadeBaseY = 32;
static const int cascadeStepX = 24;
static const int cascadeStepY = 24;

// Commands
static const char *termcmd    = "xterm";
static const char *menucmd    = "dmenu_run";
static const char *volup      = "wpctl set-volume -l 1.5 @DEFAULT_AUDIO_SINK@ 5%+";
static const char *voldown    = "wpctl set-volume @DEFAULT_AUDIO_SINK@ 5%-";
static const char *volmute    = "wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle";
static const char *micmute    = "wpctl set-mute @DEFAULT_AUDIO_SOURCE@ toggle";
static const char *brightup   = "brightnessctl set +5%";
static const char *brightdown = "brightnessctl set 5%-";

// Keybinds: { modifiers, keysym, Action, command, arg }
// Mod4 = Super/Win, Mod1 = Alt. Workspace arg is 0-indexed (0 = workspace 1).
static const Keybind keys[] = {
    // Launchers and session
    {Mod4Mask,            XK_Return, Action::Spawn,        termcmd,  0},
    {Mod4Mask,            XK_s,      Action::Spawn,        menucmd,  0},
    {Mod4Mask | ShiftMask,XK_q,      Action::CloseWindow,  nullptr,  0},
    {Mod4Mask | ShiftMask,XK_e,      Action::Quit,         nullptr,  0},

    // Media and brightness
    {0, XF86XK_AudioRaiseVolume,   Action::Spawn, volup,      0},
    {0, XF86XK_AudioLowerVolume,   Action::Spawn, voldown,    0},
    {0, XF86XK_AudioMute,          Action::Spawn, volmute,    0},
    {0, XF86XK_AudioMicMute,       Action::Spawn, micmute,    0},
    {0, XF86XK_MonBrightnessUp,     Action::Spawn, brightup,   0},
    {0, XF86XK_MonBrightnessDown,   Action::Spawn, brightdown, 0},

    // Window states and bar
    {Mod4Mask,           XK_f,      Action::ToggleFullscreen, nullptr, 0},
    {Mod4Mask,           XK_space,  Action::ToggleFloating,   nullptr, 0},
    {Mod4Mask,           XK_m,      Action::CycleWindowState, nullptr, 0},
    {Mod4Mask | Mod1Mask,XK_m,      Action::ToggleMonocle,    nullptr, 0},
    {Mod4Mask,           XK_Tab,    Action::CycleFocus,       nullptr, 0},
    {Mod4Mask,           XK_b,      Action::ToggleBar,        nullptr, 0},

    // Focus (Super + arrows)
    {Mod4Mask, XK_Left,  Action::FocusLeft,  nullptr, 0},
    {Mod4Mask, XK_Right, Action::FocusRight, nullptr, 0},
    {Mod4Mask, XK_Up,    Action::FocusUp,    nullptr, 0},
    {Mod4Mask, XK_Down,  Action::FocusDown,  nullptr, 0},

    // Swap tiled windows (Super + Shift + arrows)
    {Mod4Mask | ShiftMask, XK_Left,  Action::SwapLeft,  nullptr, 0},
    {Mod4Mask | ShiftMask, XK_Right, Action::SwapRight, nullptr, 0},
    {Mod4Mask | ShiftMask, XK_Up,    Action::SwapUp,    nullptr, 0},
    {Mod4Mask | ShiftMask, XK_Down,  Action::SwapDown,  nullptr, 0},

    // Resize (Super + Alt + arrows)
    {Mod4Mask | Mod1Mask, XK_Left,  Action::ResizeLeft,  nullptr, 0},
    {Mod4Mask | Mod1Mask, XK_Right, Action::ResizeRight, nullptr, 0},
    {Mod4Mask | Mod1Mask, XK_Up,    Action::ResizeUp,    nullptr, 0},
    {Mod4Mask | Mod1Mask, XK_Down,  Action::ResizeDown,  nullptr, 0},

    // Move / float (Super + Ctrl + arrows)
    {Mod4Mask | ControlMask, XK_Left,  Action::MoveLeft,  nullptr, 0},
    {Mod4Mask | ControlMask, XK_Right, Action::MoveRight, nullptr, 0},
    {Mod4Mask | ControlMask, XK_Up,    Action::MoveUp,    nullptr, 0},
    {Mod4Mask | ControlMask, XK_Down,  Action::MoveDown,  nullptr, 0},

    // Multi-monitor (Super + Alt/Ctrl + Shift + Left/Right)
    {Mod4Mask | Mod1Mask | ShiftMask,    XK_Left,  Action::FocusMonPrev, nullptr, 0},
    {Mod4Mask | Mod1Mask | ShiftMask,    XK_Right, Action::FocusMonNext, nullptr, 0},
    {Mod4Mask | ControlMask | ShiftMask, XK_Left,  Action::SendMonPrev,  nullptr, 0},
    {Mod4Mask | ControlMask | ShiftMask, XK_Right, Action::SendMonNext,  nullptr, 0},

    // Switch workspace (Super + 1-9)
    {Mod4Mask, XK_1, Action::SwitchWorkspace, nullptr, 0},
    {Mod4Mask, XK_2, Action::SwitchWorkspace, nullptr, 1},
    {Mod4Mask, XK_3, Action::SwitchWorkspace, nullptr, 2},
    {Mod4Mask, XK_4, Action::SwitchWorkspace, nullptr, 3},
    {Mod4Mask, XK_5, Action::SwitchWorkspace, nullptr, 4},
    {Mod4Mask, XK_6, Action::SwitchWorkspace, nullptr, 5},
    {Mod4Mask, XK_7, Action::SwitchWorkspace, nullptr, 6},
    {Mod4Mask, XK_8, Action::SwitchWorkspace, nullptr, 7},
    {Mod4Mask, XK_9, Action::SwitchWorkspace, nullptr, 8},

    // Move window to workspace (Super + Shift + 1-9)
    {Mod4Mask | ShiftMask, XK_1, Action::MoveToWorkspace, nullptr, 0},
    {Mod4Mask | ShiftMask, XK_2, Action::MoveToWorkspace, nullptr, 1},
    {Mod4Mask | ShiftMask, XK_3, Action::MoveToWorkspace, nullptr, 2},
    {Mod4Mask | ShiftMask, XK_4, Action::MoveToWorkspace, nullptr, 3},
    {Mod4Mask | ShiftMask, XK_5, Action::MoveToWorkspace, nullptr, 4},
    {Mod4Mask | ShiftMask, XK_6, Action::MoveToWorkspace, nullptr, 5},
    {Mod4Mask | ShiftMask, XK_7, Action::MoveToWorkspace, nullptr, 6},
    {Mod4Mask | ShiftMask, XK_8, Action::MoveToWorkspace, nullptr, 7},
    {Mod4Mask | ShiftMask, XK_9, Action::MoveToWorkspace, nullptr, 8},
};
