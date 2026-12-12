#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/cursorfont.h>
#include <X11/extensions/Xrandr.h>
#ifdef USE_XFT
#include <X11/Xft/Xft.h>
#endif

#include <algorithm>
#include <array>
#include <cstddef>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

#include <fcntl.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

namespace mwm {

enum class Action {
    Spawn,
    CloseWindow,
    ToggleFloating,
    ToggleFullscreen,
    CycleWindowState,
    CycleFocus,
    FocusMonNext,
    FocusMonPrev,
    SendMonNext,
    SendMonPrev,
    FocusLeft,
    FocusRight,
    FocusUp,
    FocusDown,
    SwapLeft,
    SwapRight,
    SwapUp,
    SwapDown,
    ResizeLeft,
    ResizeRight,
    ResizeUp,
    ResizeDown,
    MoveLeft,
    MoveRight,
    MoveUp,
    MoveDown,
    SwitchWorkspace,
    MoveToWorkspace,
    Quit,
    ToggleBar,
    ToggleMonocle
};

enum class Direction { Left, Right, Up, Down };

struct Keybind {
    unsigned int modifiers;
    KeySym keysym;
    Action action;
    const char *cmd = nullptr;
    int arg = 0;
};

struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};

struct Client {
    Window win = None;
    Window transientFor = None;
    int workspace = 0;
    int monitor = 0;
    bool floating = false;
    bool fullscreen = false;
    bool mapped = false;
    bool clientHidden = false;
    int x = 0;
    int y = 0;
    int w = 100;
    int h = 100;
    int pendingUnmaps = 0;
    int appliedX = 0;
    int appliedY = 0;
    int appliedW = 0;
    int appliedH = 0;
    int appliedBw = 0;
    bool appliedSet = false;
    long strut[12] = {};
    char title[256] = {};
};

struct Workspace {
    std::vector<Client *> tiled;
    std::vector<double> colRatios;
    std::vector<double> rowRatios;
    Client *focused = nullptr;
    bool monocle = false;
};

struct Monitor {
    Rect geom;
    Rect work;
    int selws = 0;
    Client *focused = nullptr;
    unsigned long crtc = 0;
};

class WM {
  public:
    WM();
    ~WM();
    WM(const WM &) = delete;
    WM &operator=(const WM &) = delete;
    void run();

  private:
    Display *dpy_ = nullptr;
    int screen_ = 0;
    Window root_ = None;
    Window checkWin_ = None;
    int screenW_ = 0;
    int screenH_ = 0;
    bool running_ = false;

    Atom aSupporting = None;
    Atom aSupported = None;
    Atom aClientList = None;
    Atom aClientListStacking = None;
    Atom aActiveWindow = None;
    Atom aWorkarea = None;
    Atom aCurrentDesktop = None;
    Atom aNumberOfDesktops = None;
    Atom aDesktopNames = None;
    Atom aWmName = None;
    Atom aWmDesktop = None;
    Atom aWmStrut = None;
    Atom aWmStrutPartial = None;
    Atom aWindowType = None;
    Atom aTypeDock = None;
    Atom aTypeDesktop = None;
    Atom aTypeDialog = None;
    Atom aState = None;
    Atom aStateFullscreen = None;
    Atom aStateFocused = None;
    Atom aStateAbove = None;
    Atom aStateHidden = None;
    Atom aCloseWindow = None;
    Atom aUtf8 = None;
    Atom aDeleteWindow = None;
    Atom aProtocols = None;
    Atom aTransientFor = None;
    Atom aWmState = None;
    Atom aMotifHints = None;

    Cursor cursorDefault_ = None;
    Cursor cursorMove_ = None;
    Cursor cursorResize_ = None;
    unsigned long borderFocused_ = 0;
    unsigned long borderUnfocused_ = 0;

    std::array<Monitor, 8> monitors_{};
    int nmon_ = 1;
    int selmon_ = 0;
    int rrBase_ = -1;

    std::vector<Workspace> workspaces_;
    std::vector<Client *> clients_;
    std::vector<Client *> docks_;
    std::vector<Client *> desktops_;
    Client *focused_ = nullptr;

    enum class DragMode { Idle, Move, Resize };
    DragMode dragMode_ = DragMode::Idle;
    Client *dragClient_ = nullptr;
    int dragStartX_ = 0;
    int dragStartY_ = 0;
    int dragOrigX_ = 0;
    int dragOrigY_ = 0;
    int dragOrigW_ = 0;
    int dragOrigH_ = 0;
    bool dragAnchorLeft_ = false;
    bool dragAnchorTop_ = false;

    std::vector<KeyCode> keycodes_;

    Window barWin_[8] = {};
    GC barGC_ = nullptr;
    XFontStruct *barFont_ = nullptr;
#ifdef USE_XFT
    XftDraw *barDraw_[8] = {};
    XftFont *barXftFont_ = nullptr;
    XftColor barFgX_ = {};
    XftColor barSelFgX_ = {};
    bool barXft_ = false;
#endif
    unsigned long barBg_ = 0;
    unsigned long barFg_ = 0;
    unsigned long barSelBg_ = 0;
    unsigned long barSelFg_ = 0;
    unsigned long barLine_ = 0;
    bool barOn_ = false;
    bool barTop_ = true;
    bool barVisible_ = true;
    int barH_ = 0;
    char barStatus_[256] = {};

    int curWs() const { return monitors_[selmon_].selws; }
    bool visibleOn(Client *c, int m) const {
        return c->monitor == m && monitors_[m].selws == c->workspace;
    }

    void setupAtoms();
    void setupCheckWindow();
    void setupRootProperties();
    void setupRootCursor();
    void setupRootBackground();
    void setupMonitors();
    void updateMonitors();
    Client *clientForWindow(Window win) const;
    Client *findClient(Window win) const;
    Client *findDock(Window win) const;
    Client *findDesktop(Window win) const;
    bool isManaged(Client *c) const;
    void clearStaleRefs(Client *c);
    void cancelDrag();
    bool isDockWindow(Window win) const;
    bool isDesktopWindow(Window win) const;
    bool shouldFloat(Client *c) const;
    Client *workspaceFocus(int index) const;
    void refreshTitle(Client *c);
    void mapClient(Client *c);
    void hideClient(Client *c);
    void manage(Window win);
    void unmanage(Client *c);
    void scanExisting();
    void setFocus(Client *c, bool raise = true);
    void handleConfigureRequest(const XConfigureRequestEvent &ev);
    bool isTiled(Client *c) const;
    int tiledIndex(Client *c) const;
    void insertTiled(Client *c);
    void removeTiled(Client *c);
    void applyRect(Client *c, Rect rect) const;
    void configureFloating(Client *c) const;
    void resizeWindow(Direction dir);
    void layout();
    void grabKeys();
    void grabButtons();
    void applyButtonGrabs(Client *c, bool focused);
    void switchWorkspace(int index);
    void sendToWorkspace(Client *c, int index);
    void focusMonitor(int delta);
    void sendToMonitor(int delta);
    void toggleFloating(Client *c);
    void toggleFullscreen(Client *c);
    void toggleMonocle();
    void cycleWindowState();
    void cycleFocus();
    void closeClient(Client *c);
    Client *directionalNeighbour(Client *from, Direction dir) const;
    Client *monocleNeighbour(Client *from, Direction dir) const;
    void focusDirection(Direction dir);
    void swapDirection(Direction dir);
    void moveWindow(Direction dir);
    void manualMove(Direction dir);
    void handleKey(const XKeyEvent &ev);
    void handleButtonPress(const XButtonEvent &ev);
    void handleMotionNotify(const XMotionEvent &ev);
    void handleButtonRelease(const XButtonEvent &ev);
    void updateSupported();
    void updateDesktopProperties();
    void updateClientList();
    void updateActiveWindow();
    Rect computeWorkarea(const Monitor &mon) const;
    void updateWorkarea(bool relayout = true);
    void readStrut(Client *c);
    void updateNetState(Client *c);
    void applyFullscreenState(Client *c);
    void handleClientMessage(const XClientMessageEvent &ev);
    void handlePropertyNotify(const XPropertyEvent &ev);
    void setupBar();
    void destroyBar();
    void layoutBars();
    void drawBars();
    void drawBar(int m);
    void readBarStatus();
    void toggleBar();
    Rect barRect(int m) const;
    bool isBarWindow(Window win) const;
    int barMonitor(Window win) const;
    int barTagAt(int m, int x) const;
    int barTextW(const char *s, int n) const;
    int barLrpad() const;
    int barTagWidth(int i) const;
    void updateBarStrut(int m);
};

#include "config.hpp"

static bool xBadAccess = false;

static int xErrorHandler(Display *, XErrorEvent *event) {
    if (event->error_code == BadAccess)
        xBadAccess = true;
    std::fprintf(stderr, "mwm: X error %d (resource 0x%lx)\n",
                 static_cast<int>(event->error_code),
                 static_cast<unsigned long>(event->resourceid));
    return 0;
}

static void spawnShellCommand(const char *cmd) {
    if (!cmd || !*cmd)
        return;
    pid_t pid = ::fork();
    if (pid < 0)
        return;
    if (pid == 0) {
        ::setsid();
        int devnull = ::open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            ::dup2(devnull, STDIN_FILENO);
            ::dup2(devnull, STDOUT_FILENO);
            ::dup2(devnull, STDERR_FILENO);
            if (devnull > STDERR_FILENO)
                ::close(devnull);
        }
        ::execl("/bin/sh", "sh", "-c", cmd, static_cast<char *>(nullptr));
        ::_exit(127);
    }
}

static unsigned long parseColor(const char *text) {
    if (!text)
        return 0;
    bool hash = text[0] == '#';
    const char *s = hash ? text + 1 : text;
    unsigned long v = std::strtoul(s, nullptr, 16);
    if (hash && std::strlen(s) == 3) {
        unsigned long r = (v >> 8) & 0xf;
        unsigned long g = (v >> 4) & 0xf;
        unsigned long b = v & 0xf;
        return (r * 17 << 16) | (g * 17 << 8) | (b * 17);
    }
    return v;
}

static unsigned long allocColor(Display *dpy, Colormap cmap, const char *text) {
    unsigned long rgb = parseColor(text);
    XColor color{};
    color.red = static_cast<unsigned short>(((rgb >> 16) & 0xff) * 257);
    color.green = static_cast<unsigned short>(((rgb >> 8) & 0xff) * 257);
    color.blue = static_cast<unsigned short>((rgb & 0xff) * 257);
    if (XAllocColor(dpy, cmap, &color) != 0)
        return color.pixel;
    return rgb;
}

template <typename Vec> static Client *findByWindow(const Vec &v, Window win) {
    for (Client *c : v)
        if (c->win == win)
            return c;
    return nullptr;
}

static int tagLabel(int i, char *buf, size_t size) {
    if (!buf || size == 0)
        return 0;
    const int count = static_cast<int>(sizeof(tags) / sizeof(tags[0]));
    if (i >= 0 && i < count && tags[i])
        std::snprintf(buf, size, "%s", tags[i]);
    else
        std::snprintf(buf, size, "%d", i + 1);
    buf[size - 1] = '\0';
    return static_cast<int>(std::strlen(buf));
}

static int ceilSqrt(int n) {
    int r = 1;
    while (r * r < n)
        ++r;
    return r;
}

static int roundHalfUp(double v) { return static_cast<int>(v + 0.5); }

static int clampi(int v, int lo, int hi) {
    if (hi < lo)
        hi = lo;
    return v < lo ? lo : (v > hi ? hi : v);
}

static void ensureRatios(std::vector<double> &v, int n) {
    if (static_cast<int>(v.size()) != n)
        v.assign(static_cast<size_t>(n), 1.0);
}

static int propValues(Display *dpy, Window win, Atom prop, Atom type,
                      long *out, int max) {
    Atom actual = None;
    int format = 0;
    unsigned long nitems = 0;
    unsigned long after = 0;
    unsigned char *data = nullptr;
    int got = 0;
    if (XGetWindowProperty(dpy, win, prop, 0, static_cast<long>(max), False,
                           type, &actual, &format, &nitems, &after,
                           &data) == Success &&
        data && format == 32 && nitems >= 1) {
        got = static_cast<int>(std::min<unsigned long>(
            nitems, static_cast<unsigned long>(max)));
        auto *values = reinterpret_cast<long *>(data);
        for (int i = 0; i < got; ++i)
            out[i] = values[i];
    }
    if (data)
        XFree(data);
    return got;
}

static long propLong(Display *dpy, Window win, Atom prop, Atom type) {
    long value = 0;
    if (propValues(dpy, win, prop, type, &value, 1) >= 1)
        return value;
    return 0;
}

static bool propHasAtom(Display *dpy, Window win, Atom prop, Atom value) {
    Atom actual = None;
    int format = 0;
    unsigned long nitems = 0;
    unsigned long after = 0;
    unsigned char *data = nullptr;
    bool found = false;
    if (XGetWindowProperty(dpy, win, prop, 0, 32, False, XA_ATOM, &actual,
                           &format, &nitems, &after, &data) == Success &&
        data && format == 32) {
        auto *atoms = reinterpret_cast<Atom *>(data);
        for (unsigned long i = 0; i < nitems; ++i)
            if (atoms[i] == value)
                found = true;
    }
    if (data)
        XFree(data);
    return found;
}

static int textProp(Display *dpy, Window win, Atom prop, char *buf, int size) {
    if (!buf || size <= 1)
        return 0;
    buf[0] = '\0';
    Atom actual = None;
    int format = 0;
    unsigned long nitems = 0;
    unsigned long after = 0;
    unsigned char *data = nullptr;
    int len = 0;
    if (XGetWindowProperty(dpy, win, prop, 0, static_cast<long>(size - 1),
                           False, AnyPropertyType, &actual, &format, &nitems,
                           &after, &data) == Success &&
        data && format == 8 && nitems >= 1) {
        len = static_cast<int>(std::min<unsigned long>(
            nitems, static_cast<unsigned long>(size - 1)));
        std::memcpy(buf, data, static_cast<size_t>(len));
        buf[len] = '\0';
    }
    if (data)
        XFree(data);
    return len;
}

static int windowText(Display *dpy, Window win, Atom utf8, char *buf, int size) {
    int n = textProp(dpy, win, utf8, buf, size);
    if (n > 0)
        return n;
    return textProp(dpy, win, XA_WM_NAME, buf, size);
}

static int utf8Boundary(const char *s, int len) {
    while (len > 0) {
        unsigned char c = static_cast<unsigned char>(s[len]);
        if ((c & 0xc0) != 0x80)
            break;
        --len;
    }
    return len;
}

static void sendConfigureNotify(Display *dpy, Client *c) {
    XConfigureEvent ce{};
    ce.type = ConfigureNotify;
    ce.display = dpy;
    ce.event = c->win;
    ce.window = c->win;
    ce.x = c->appliedSet ? c->appliedX : c->x;
    ce.y = c->appliedSet ? c->appliedY : c->y;
    ce.width = std::max(
        1, c->appliedW > 0 ? c->appliedW - 2 * c->appliedBw
                           : c->w - 2 * static_cast<int>(borderpx));
    ce.height = std::max(
        1, c->appliedH > 0 ? c->appliedH - 2 * c->appliedBw
                            : c->h - 2 * static_cast<int>(borderpx));
    ce.border_width = c->appliedBw;
    ce.above = None;
    ce.override_redirect = False;
    XSendEvent(dpy, c->win, False, StructureNotifyMask,
               reinterpret_cast<XEvent *>(&ce));
}

static const unsigned int grabExtras[] = {0, LockMask, Mod2Mask,
                                          LockMask | Mod2Mask};

WM::WM() : workspaces_(static_cast<size_t>(nworkspaces)) {
    dpy_ = XOpenDisplay(nullptr);
    if (!dpy_) {
        std::fprintf(stderr, "mwm: cannot open display (is X running?)\n");
        std::exit(1);
    }
    XSetErrorHandler(xErrorHandler);
    XSetCloseDownMode(dpy_, RetainPermanent);
    screen_ = DefaultScreen(dpy_);
    root_ = RootWindow(dpy_, screen_);
    screenW_ = DisplayWidth(dpy_, screen_);
    screenH_ = DisplayHeight(dpy_, screen_);
    monitors_[0].geom = {0, 0, screenW_, screenH_};
    monitors_[0].work = monitors_[0].geom;
    Colormap cmap = DefaultColormap(dpy_, screen_);
    borderFocused_ = allocColor(dpy_, cmap, col_focus);
    borderUnfocused_ = allocColor(dpy_, cmap, col_unfocus);
}

WM::~WM() {
    if (!dpy_)
        return;
    Atom props[] = {aSupporting,     aSupported,      aClientList,
                    aClientListStacking, aActiveWindow,   aWorkarea,
                    aCurrentDesktop, aNumberOfDesktops, aDesktopNames};
    for (Atom a : props)
        if (a != None)
            XDeleteProperty(dpy_, root_, a);
    for (Client *c : clients_) {
        XSetWindowBorderWidth(dpy_, c->win, 0);
        if (!c->clientHidden)
            XMapWindow(dpy_, c->win);
    }
    XSetInputFocus(dpy_, root_, RevertToPointerRoot, CurrentTime);
    XUngrabKey(dpy_, AnyKey, AnyModifier, root_);
    XUngrabButton(dpy_, AnyButton, AnyModifier, root_);
    if (cursorDefault_ != None)
        XUndefineCursor(dpy_, root_);
    if (checkWin_ != None)
        XDestroyWindow(dpy_, checkWin_);
    destroyBar();
    for (Client *c : clients_)
        delete c;
    for (Client *c : docks_)
        delete c;
    for (Client *c : desktops_)
        delete c;
    if (cursorDefault_ != None)
        XFreeCursor(dpy_, cursorDefault_);
    if (cursorMove_ != None)
        XFreeCursor(dpy_, cursorMove_);
    if (cursorResize_ != None)
        XFreeCursor(dpy_, cursorResize_);
    XCloseDisplay(dpy_);
    dpy_ = nullptr;
}

void WM::setupAtoms() {
    auto atom = [this](const char *name) {
        return XInternAtom(dpy_, name, False);
    };
    aSupporting = atom("_NET_SUPPORTING_WM_CHECK");
    aSupported = atom("_NET_SUPPORTED");
    aClientList = atom("_NET_CLIENT_LIST");
    aClientListStacking = atom("_NET_CLIENT_LIST_STACKING");
    aActiveWindow = atom("_NET_ACTIVE_WINDOW");
    aWorkarea = atom("_NET_WORKAREA");
    aCurrentDesktop = atom("_NET_CURRENT_DESKTOP");
    aNumberOfDesktops = atom("_NET_NUMBER_OF_DESKTOPS");
    aDesktopNames = atom("_NET_DESKTOP_NAMES");
    aWmName = atom("_NET_WM_NAME");
    aWmDesktop = atom("_NET_WM_DESKTOP");
    aWmStrut = atom("_NET_WM_STRUT");
    aWmStrutPartial = atom("_NET_WM_STRUT_PARTIAL");
    aWindowType = atom("_NET_WM_WINDOW_TYPE");
    aTypeDock = atom("_NET_WM_WINDOW_TYPE_DOCK");
    aTypeDesktop = atom("_NET_WM_WINDOW_TYPE_DESKTOP");
    aTypeDialog = atom("_NET_WM_WINDOW_TYPE_DIALOG");
    aState = atom("_NET_WM_STATE");
    aStateFullscreen = atom("_NET_WM_STATE_FULLSCREEN");
    aStateFocused = atom("_NET_WM_STATE_FOCUSED");
    aStateAbove = atom("_NET_WM_STATE_ABOVE");
    aStateHidden = atom("_NET_WM_STATE_HIDDEN");
    aCloseWindow = atom("_NET_CLOSE_WINDOW");
    aUtf8 = atom("UTF8_STRING");
    aWmState = atom("WM_STATE");
    aDeleteWindow = atom("WM_DELETE_WINDOW");
    aProtocols = atom("WM_PROTOCOLS");
    aTransientFor = XA_WM_TRANSIENT_FOR;
    aMotifHints = atom("_MOTIF_WM_HINTS");
    XSelectInput(dpy_, root_,
                 SubstructureRedirectMask | SubstructureNotifyMask |
                     PropertyChangeMask | ButtonPressMask | ExposureMask);
    XSync(dpy_, False);
    if (xBadAccess) {
        std::fprintf(stderr, "mwm: another window manager is already running\n");
        std::exit(1);
    }
    xBadAccess = false;
}

void WM::setupCheckWindow() {
    checkWin_ = XCreateSimpleWindow(dpy_, root_, -100, -100, 1, 1, 0, 0, 0);
    const char *name = "mwm";
    int len = static_cast<int>(std::strlen(name));
    XChangeProperty(dpy_, checkWin_, aWmName, aUtf8, 8, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(name), len);
    XChangeProperty(dpy_, checkWin_, XA_WM_NAME, XA_STRING, 8, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(name), len);
    XChangeProperty(dpy_, checkWin_, aSupporting, XA_WINDOW, 32,
                    PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&checkWin_), 1);
    XChangeProperty(dpy_, root_, aSupporting, XA_WINDOW, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&checkWin_), 1);
}

void WM::setupRootProperties() {
    updateSupported();
    updateDesktopProperties();
    updateWorkarea(false);
    updateClientList();
    updateActiveWindow();
}

void WM::setupRootCursor() {
    cursorDefault_ = XCreateFontCursor(dpy_, XC_left_ptr);
    cursorMove_ = XCreateFontCursor(dpy_, XC_fleur);
    cursorResize_ = XCreateFontCursor(dpy_, XC_bottom_right_corner);
    if (cursorDefault_ != None)
        XDefineCursor(dpy_, root_, cursorDefault_);
}

void WM::setupRootBackground() {
    if (col_bg[0] == '\0')
        return;
    Atom pixmapAtom = XInternAtom(dpy_, "_XROOTPMAP_ID", False);
    long existing = 0;
    if (pixmapAtom != None &&
        propValues(dpy_, root_, pixmapAtom, XA_PIXMAP, &existing, 1) >= 1 &&
        existing != 0)
        return;
    Colormap cmap = DefaultColormap(dpy_, screen_);
    XSetWindowBackground(dpy_, root_, allocColor(dpy_, cmap, col_bg));
    XClearWindow(dpy_, root_);
}

void WM::setupMonitors() {
    int err = 0;
    if (XRRQueryExtension(dpy_, &rrBase_, &err)) {
        XRRSelectInput(dpy_, root_,
                       RRScreenChangeNotifyMask | RRCrtcChangeNotifyMask);
        updateMonitors();
    }
}

void WM::updateMonitors() {
    Monitor old[8];
    int oldn = nmon_;
    for (int i = 0; i < oldn; ++i)
        old[i] = monitors_[i];
    Monitor next[8]{};
    int n = 0;
    if (rrBase_ >= 0) {
        XRRScreenResources *res = XRRGetScreenResourcesCurrent(dpy_, root_);
        if (res) {
            for (int i = 0; i < res->noutput && n < 8; ++i) {
                XRROutputInfo *out =
                    XRRGetOutputInfo(dpy_, res, res->outputs[i]);
                if (!out)
                    continue;
                if (out->connection == RR_Connected && out->crtc != None) {
                    bool dup = false;
                    for (int j = 0; j < n; ++j)
                        if (next[j].crtc ==
                            static_cast<unsigned long>(out->crtc))
                            dup = true;
                    if (!dup) {
                        XRRCrtcInfo *info =
                            XRRGetCrtcInfo(dpy_, res, out->crtc);
                        if (info) {
                            if (info->width > 0 && info->height > 0) {
                                next[n].geom = {
                                    info->x, info->y,
                                    static_cast<int>(info->width),
                                    static_cast<int>(info->height)};
                                next[n].work = next[n].geom;
                                next[n].crtc =
                                    static_cast<unsigned long>(out->crtc);
                                ++n;
                            }
                            XRRFreeCrtcInfo(info);
                        }
                    }
                }
                XRRFreeOutputInfo(out);
            }
            XRRFreeScreenResources(res);
        }
    }
    if (n == 0) {
        next[0].geom = {0, 0, screenW_, screenH_};
        next[0].work = next[0].geom;
        n = 1;
    }
    for (int i = 0; i < n && i < oldn; ++i) {
        next[i].selws = old[i].selws;
        next[i].focused = old[i].focused;
    }
    std::vector<char> used(static_cast<size_t>(std::max(0, nworkspaces)), 0);
    for (int i = 0; i < n; ++i) {
        int ws = next[i].selws;
        bool bad = ws < 0 || ws >= nworkspaces ||
                   (ws < static_cast<int>(used.size()) && used[ws]);
        if (bad) {
            int cand = 0;
            while (cand < nworkspaces &&
                   cand < static_cast<int>(used.size()) && used[cand])
                ++cand;
            next[i].selws = cand < nworkspaces ? cand : 0;
            ws = next[i].selws;
        }
        if (ws >= 0 && ws < static_cast<int>(used.size()))
            used[ws] = 1;
    }
    if (selmon_ >= n)
        selmon_ = 0;
    for (int i = 0; i < n; ++i)
        monitors_[i] = next[i];
    nmon_ = n;
    for (Client *c : clients_) {
        int found = selmon_;
        for (int m = 0; m < nmon_; ++m)
            if (monitors_[m].selws == c->workspace)
                found = m;
        c->monitor = found;
    }
}

Client *WM::findClient(Window win) const { return findByWindow(clients_, win); }
Client *WM::findDock(Window win) const { return findByWindow(docks_, win); }
Client *WM::findDesktop(Window win) const {
    return findByWindow(desktops_, win);
}

bool WM::isManaged(Client *c) const {
    return c && std::find(clients_.begin(), clients_.end(), c) != clients_.end();
}

void WM::cancelDrag() {
    if (dragMode_ == DragMode::Idle) {
        dragClient_ = nullptr;
        return;
    }
    dragMode_ = DragMode::Idle;
    dragClient_ = nullptr;
    XUngrabPointer(dpy_, CurrentTime);
    if (cursorDefault_ != None)
        XDefineCursor(dpy_, root_, cursorDefault_);
}

void WM::clearStaleRefs(Client *c) {
    if (!c)
        return;
    for (Workspace &ws : workspaces_)
        if (ws.focused == c)
            ws.focused = nullptr;
    for (Monitor &mon : monitors_)
        if (mon.focused == c)
            mon.focused = nullptr;
    if (dragClient_ == c)
        cancelDrag();
}

bool WM::isDockWindow(Window win) const {
    return propHasAtom(dpy_, win, aWindowType, aTypeDock);
}

bool WM::isDesktopWindow(Window win) const {
    return propHasAtom(dpy_, win, aWindowType, aTypeDesktop);
}

bool WM::shouldFloat(Client *c) const {
    if (c->transientFor != None && findClient(c->transientFor))
        return true;
    if (propHasAtom(dpy_, c->win, aWindowType, aTypeDialog))
        return true;
    XSizeHints hints{};
    long supplied = 0;
    if (XGetWMNormalHints(dpy_, c->win, &hints, &supplied)) {
        bool hasMin = (hints.flags & PMinSize) != 0;
        bool hasMax = (hints.flags & PMaxSize) != 0;
        if (hasMin && hasMax && hints.min_width > 0 && hints.min_height > 0 &&
            hints.min_width == hints.max_width &&
            hints.min_height == hints.max_height)
            return true;
    }
    return false;
}

Client *WM::workspaceFocus(int index) const {
    if (index < 0 || index >= static_cast<int>(workspaces_.size()))
        return nullptr;
    const Workspace &ws = workspaces_[static_cast<size_t>(index)];
    int showMon = -1;
    for (int m = 0; m < nmon_; ++m)
        if (monitors_[m].selws == index)
            showMon = m;
    auto ok = [&](Client *cand) {
        return isManaged(cand) && cand->workspace == index &&
               (showMon < 0 || cand->monitor == showMon);
    };
    if (ok(ws.focused))
        return ws.focused;
    for (Client *tc : ws.tiled)
        if (ok(tc))
            return tc;
    for (Client *c : clients_)
        if (ok(c))
            return c;
    return nullptr;
}

void WM::refreshTitle(Client *c) {
    if (c)
        windowText(dpy_, c->win, aWmName, c->title,
                   static_cast<int>(sizeof(c->title)));
}

void WM::mapClient(Client *c) {
    if (c->mapped)
        return;
    XMapWindow(dpy_, c->win);
    c->mapped = true;
}

void WM::hideClient(Client *c) {
    if (!c || !c->mapped)
        return;
    XWindowAttributes attr{};
    if (!XGetWindowAttributes(dpy_, c->win, &attr) ||
        attr.map_state != IsViewable) {
        c->mapped = false;
        return;
    }
    ++c->pendingUnmaps;
    c->mapped = false;
    XUnmapWindow(dpy_, c->win);
}

void WM::manage(Window win) {
    if (Client *c = findClient(win)) {
        c->clientHidden = false;
        if (visibleOn(c, c->monitor))
            mapClient(c);
        layout();
        return;
    }
    if (findDock(win) || findDesktop(win) || isBarWindow(win))
        return;
    XWindowAttributes attr{};
    if (!XGetWindowAttributes(dpy_, win, &attr) || attr.override_redirect)
        return;
    auto *c = new Client{};
    c->win = win;
    c->x = attr.x;
    c->y = attr.y;
    c->w = std::max(1, attr.width);
    c->h = std::max(1, attr.height);
    refreshTitle(c);
    if (isDesktopWindow(win)) {
        XSetWindowBorderWidth(dpy_, win, 0);
        XSelectInput(dpy_, win, PropertyChangeMask);
        desktops_.push_back(c);
        XMapWindow(dpy_, win);
        XLowerWindow(dpy_, win);
        return;
    }
    if (isDockWindow(win)) {
        readStrut(c);
        XSelectInput(dpy_, win, PropertyChangeMask);
        docks_.push_back(c);
        updateWorkarea(true);
        return;
    }
    c->transientFor =
        static_cast<Window>(propLong(dpy_, win, aTransientFor, XA_WINDOW));
    c->monitor = selmon_;
    c->workspace = monitors_[selmon_].selws;
    if (Client *owner = findClient(c->transientFor)) {
        c->workspace = owner->workspace;
        c->monitor = owner->monitor;
    }
    XSetWindowBorderWidth(dpy_, win, static_cast<unsigned int>(borderpx));
    XSetWindowBorder(dpy_, win, borderUnfocused_);
    XSelectInput(dpy_, win, PropertyChangeMask | EnterWindowMask);
    applyButtonGrabs(c, false);
    clients_.push_back(c);
    if (shouldFloat(c)) {
        c->floating = true;
        Rect wa = computeWorkarea(monitors_[c->monitor]);
        int w = c->w > 1 ? c->w : static_cast<int>(wa.w * floatfrac);
        int h = c->h > 1 ? c->h : static_cast<int>(wa.h * floatfrac);
        w = clampi(w, 1, wa.w) + 2 * static_cast<int>(borderpx);
        h = clampi(h, 1, wa.h) + 2 * static_cast<int>(borderpx);
        c->w = w;
        c->h = h;
        c->x = wa.x + std::max(0, (wa.w - w) / 2);
        c->y = wa.y + std::max(0, (wa.h - h) / 2);
    } else {
        insertTiled(c);
    }
    long ws = c->workspace;
    XChangeProperty(dpy_, win, aWmDesktop, XA_CARDINAL, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&ws), 1);
    updateClientList();
    layout();
    if (visibleOn(c, c->monitor))
        setFocus(c);
    else
        hideClient(c);
}

void WM::unmanage(Client *c) {
    if (!c)
        return;
    clearStaleRefs(c);
    auto dit = std::find(desktops_.begin(), desktops_.end(), c);
    if (dit != desktops_.end()) {
        if (focused_ == c)
            focused_ = nullptr;
        desktops_.erase(dit);
        delete c;
        return;
    }
    dit = std::find(docks_.begin(), docks_.end(), c);
    if (dit != docks_.end()) {
        if (focused_ == c)
            focused_ = nullptr;
        docks_.erase(dit);
        delete c;
        updateWorkarea(true);
        return;
    }
    auto cit = std::find(clients_.begin(), clients_.end(), c);
    if (cit == clients_.end())
        return;
    int wsIndex = c->workspace;
    bool wasFocused = focused_ == c;
    removeTiled(c);
    clients_.erase(cit);
    if (focused_ == c)
        focused_ = nullptr;
    Client *next = nullptr;
    if (wsIndex == curWs())
        next = wasFocused ? workspaceFocus(wsIndex) : focused_;
    delete c;
    updateClientList();
    layout();
    if (wsIndex == curWs())
        setFocus(next, true);
    else
        updateActiveWindow();
}

void WM::scanExisting() {
    Window rootReturn = None;
    Window parentReturn = None;
    Window *children = nullptr;
    unsigned int nchildren = 0;
    if (!XQueryTree(dpy_, root_, &rootReturn, &parentReturn, &children,
                    &nchildren))
        return;
    for (unsigned int i = 0; i < nchildren; ++i) {
        Window win = children[i];
        if (win == checkWin_)
            continue;
        XWindowAttributes attr{};
        if (!XGetWindowAttributes(dpy_, win, &attr))
            continue;
        if (attr.override_redirect || attr.map_state != IsViewable)
            continue;
        manage(win);
    }
    if (children)
        XFree(children);
}

void WM::setFocus(Client *c, bool raise) {
    Client *old = focused_;
    focused_ = c;
    if (old && old != c) {
        XSetWindowBorder(dpy_, old->win, borderUnfocused_);
        updateNetState(old);
        applyButtonGrabs(old, false);
    }
    if (c) {
        if (c->monitor >= 0 && c->monitor < nmon_)
            selmon_ = c->monitor;
        if (c->workspace >= 0 &&
            c->workspace < static_cast<int>(workspaces_.size()))
            workspaces_[static_cast<size_t>(c->workspace)].focused = c;
        if (c->monitor >= 0 && c->monitor < nmon_)
            monitors_[c->monitor].focused = c;
        XSetWindowBorder(dpy_, c->win, borderFocused_);
        XSetInputFocus(dpy_, c->win, RevertToPointerRoot, CurrentTime);
        if (raise)
            XRaiseWindow(dpy_, c->win);
        applyButtonGrabs(c, true);
        updateNetState(c);
    } else {
        XSetInputFocus(dpy_, root_, RevertToPointerRoot, CurrentTime);
    }
    updateActiveWindow();
    drawBars();
}

void WM::handleConfigureRequest(const XConfigureRequestEvent &ev) {
    Client *c = findClient(ev.window);
    if (!c) {
        XWindowChanges wc{};
        wc.x = ev.x;
        wc.y = ev.y;
        wc.width = ev.width;
        wc.height = ev.height;
        wc.border_width = ev.border_width;
        wc.sibling = ev.above;
        wc.stack_mode = ev.detail;
        XConfigureWindow(dpy_, ev.window, ev.value_mask, &wc);
        if (findDesktop(ev.window))
            XLowerWindow(dpy_, ev.window);
        return;
    }
    if (c->fullscreen) {
        sendConfigureNotify(dpy_, c);
        return;
    }
    if (c->floating) {
        if (ev.value_mask & CWX)
            c->x = ev.x;
        if (ev.value_mask & CWY)
            c->y = ev.y;
        if (ev.value_mask & CWWidth)
            c->w = ev.width + 2 * static_cast<int>(borderpx);
        if (ev.value_mask & CWHeight)
            c->h = ev.height + 2 * static_cast<int>(borderpx);
        configureFloating(c);
        if (ev.value_mask & CWBorderWidth)
            XSetWindowBorderWidth(dpy_, c->win,
                                  static_cast<unsigned int>(borderpx));
        if (ev.value_mask & (CWSibling | CWStackMode)) {
            XWindowChanges wc{};
            wc.sibling = ev.above;
            wc.stack_mode = ev.detail;
            XConfigureWindow(dpy_, c->win,
                             ev.value_mask & (CWSibling | CWStackMode), &wc);
        }
        sendConfigureNotify(dpy_, c);
        return;
    }
    if (ev.value_mask & CWBorderWidth)
        XSetWindowBorderWidth(dpy_, c->win,
                              static_cast<unsigned int>(borderpx));
    layout();
    sendConfigureNotify(dpy_, c);
}

bool WM::isTiled(Client *c) const { return tiledIndex(c) >= 0; }

int WM::tiledIndex(Client *c) const {
    if (!isManaged(c) || c->workspace < 0 ||
        c->workspace >= static_cast<int>(workspaces_.size()))
        return -1;
    const Workspace &ws = workspaces_[static_cast<size_t>(c->workspace)];
    for (size_t i = 0; i < ws.tiled.size(); ++i)
        if (ws.tiled[i] == c)
            return static_cast<int>(i);
    return -1;
}

void WM::insertTiled(Client *c) {
    if (c->workspace < 0 ||
        c->workspace >= static_cast<int>(workspaces_.size()) || isTiled(c))
        return;
    Workspace &ws = workspaces_[static_cast<size_t>(c->workspace)];
    size_t pos = ws.tiled.size();
    if (ws.focused && ws.focused != c && isTiled(ws.focused))
        pos = static_cast<size_t>(tiledIndex(ws.focused)) + 1;
    ws.tiled.insert(ws.tiled.begin() + static_cast<long>(pos), c);
    ws.focused = c;
}

void WM::removeTiled(Client *c) {
    int idx = tiledIndex(c);
    if (idx < 0)
        return;
    Workspace &ws = workspaces_[static_cast<size_t>(c->workspace)];
    ws.tiled.erase(ws.tiled.begin() + idx);
    if (ws.focused == c)
        ws.focused = ws.tiled.empty() ? nullptr : ws.tiled.front();
}

void WM::applyRect(Client *c, Rect rect) const {
    int bw = c->fullscreen ? 0 : static_cast<int>(borderpx);
    if (c->appliedSet && c->appliedX == rect.x && c->appliedY == rect.y &&
        c->appliedW == rect.w && c->appliedH == rect.h &&
        c->appliedBw == bw)
        return;
    int w = std::max(1, rect.w - 2 * bw);
    int h = std::max(1, rect.h - 2 * bw);
    if (!c->fullscreen) {
        c->x = rect.x;
        c->y = rect.y;
        c->w = rect.w;
        c->h = rect.h;
    }
    XMoveResizeWindow(dpy_, c->win, rect.x, rect.y,
                      static_cast<unsigned int>(w),
                      static_cast<unsigned int>(h));
    c->appliedX = rect.x;
    c->appliedY = rect.y;
    c->appliedW = rect.w;
    c->appliedH = rect.h;
    c->appliedBw = bw;
    c->appliedSet = true;
}

void WM::configureFloating(Client *c) const {
    int mi = c->monitor >= 0 && c->monitor < nmon_ ? c->monitor : selmon_;
    Rect wa = computeWorkarea(monitors_[mi]);
    Rect r{c->x, c->y, c->w, c->h};
    r.w = clampi(r.w, 1, wa.w);
    r.h = clampi(r.h, 1, wa.h);
    r.x = clampi(r.x, wa.x, wa.x + wa.w - r.w);
    r.y = clampi(r.y, wa.y, wa.y + wa.h - r.h);
    applyRect(c, r);
}

void WM::resizeWindow(Direction dir) {
    Client *c = focused_;
    if (!c || c->fullscreen)
        return;
    Rect wa = computeWorkarea(monitors_[c->monitor]);
    if (c->floating) {
        switch (dir) {
        case Direction::Right:
            if (c->x + c->w < wa.x + wa.w)
                c->w = std::min(c->w + movepx, wa.x + wa.w - c->x);
            else {
                int nw = std::max(minsize, c->w - movepx);
                c->x += c->w - nw;
                c->w = nw;
            }
            break;
        case Direction::Left:
            if (c->x > wa.x) {
                int nx = std::max(wa.x, c->x - movepx);
                c->w += c->x - nx;
                c->x = nx;
            } else {
                c->w = std::max(minsize, c->w - movepx);
            }
            break;
        case Direction::Down:
            if (c->y + c->h < wa.y + wa.h)
                c->h = std::min(c->h + movepx, wa.y + wa.h - c->y);
            else {
                int nh = std::max(minsize, c->h - movepx);
                c->y += c->h - nh;
                c->h = nh;
            }
            break;
        case Direction::Up:
            if (c->y > wa.y) {
                int ny = std::max(wa.y, c->y - movepx);
                c->h += c->y - ny;
                c->y = ny;
            } else {
                c->h = std::max(minsize, c->h - movepx);
            }
            break;
        }
        c->w = clampi(c->w, minsize, wa.w);
        c->h = clampi(c->h, minsize, wa.h);
        c->x = clampi(c->x, wa.x, wa.x + wa.w - c->w);
        c->y = clampi(c->y, wa.y, wa.y + wa.h - c->h);
        applyRect(c, {c->x, c->y, c->w, c->h});
        return;
    }
    int idx = tiledIndex(c);
    if (idx < 0)
        return;
    Workspace &ws = workspaces_[static_cast<size_t>(c->workspace)];
    int n = static_cast<int>(ws.tiled.size());
    if (n < 2)
        return;
    auto growFrom = [&](std::vector<double> &v, int i, int nb) {
        double take = std::min(resizestep, v[static_cast<size_t>(nb)] - 0.05);
        if (take <= 0)
            return;
        v[static_cast<size_t>(nb)] -= take;
        v[static_cast<size_t>(i)] += take;
    };
    auto giveTo = [&](std::vector<double> &v, int i, int nb) {
        double give = std::min(resizestep, v[static_cast<size_t>(i)] - 0.05);
        if (give <= 0)
            return;
        v[static_cast<size_t>(i)] -= give;
        v[static_cast<size_t>(nb)] += give;
    };
    auto axis = [&](std::vector<double> &v, int i, bool forward) {
        int sz = static_cast<int>(v.size());
        if (forward) {
            if (i + 1 < sz)
                growFrom(v, i, i + 1);
            else if (i > 0)
                giveTo(v, i, i - 1);
        } else {
            if (i > 0)
                growFrom(v, i, i - 1);
            else if (i + 1 < sz)
                giveTo(v, i, i + 1);
        }
    };
    if (n == 3) {
        ensureRatios(ws.colRatios, 2);
        ensureRatios(ws.rowRatios, 2);
        if (dir == Direction::Left || dir == Direction::Right) {
            axis(ws.colRatios, idx == 0 ? 0 : 1, dir == Direction::Right);
        } else if (idx > 0) {
            axis(ws.rowRatios, idx - 1, dir == Direction::Down);
        } else {
            return;
        }
    } else {
        int cols = ceilSqrt(n);
        int rows = (n + cols - 1) / cols;
        ensureRatios(ws.colRatios, cols);
        ensureRatios(ws.rowRatios, rows);
        if (dir == Direction::Left || dir == Direction::Right) {
            if (cols < 2)
                return;
            axis(ws.colRatios, idx % cols, dir == Direction::Right);
        } else {
            if (rows < 2)
                return;
            axis(ws.rowRatios, idx / cols, dir == Direction::Down);
        }
    }
    layout();
}

void WM::layout() {
    for (Client *c : clients_)
        if (!visibleOn(c, c->monitor))
            hideClient(c);
    for (int m = 0; m < nmon_; ++m) {
        Monitor &mon = monitors_[m];
        mon.work = computeWorkarea(mon);
        Workspace &ws = workspaces_[static_cast<size_t>(mon.selws)];
        int tiledCount = 0;
        for (Client *tc : ws.tiled)
            if (tc->monitor == m)
                ++tiledCount;
        bool smart = smartgaps && tiledCount <= 1;
        int oh = smart ? 0 : static_cast<int>(gapout);
        int ov = smart ? 0 : static_cast<int>(gapout);
        int ih = smart ? 0 : static_cast<int>(gapin) / 2;
        int iv = smart ? 0 : static_cast<int>(gapin) / 2;
        Rect inner{mon.work.x + oh, mon.work.y + ov,
                   std::max(1, mon.work.w - 2 * oh),
                   std::max(1, mon.work.h - 2 * ov)};
        auto cellRect = [ih, iv](Rect cell) {
            return Rect{cell.x + ih, cell.y + iv, std::max(1, cell.w - 2 * ih),
                        std::max(1, cell.h - 2 * iv)};
        };
        if (ws.monocle && tiledCount > 0) {
            for (Client *tc : ws.tiled) {
                if (tc->monitor != m || tc->fullscreen)
                    continue;
                applyRect(tc, cellRect(inner));
            }
            if (ws.focused && ws.focused->monitor == m)
                XRaiseWindow(dpy_, ws.focused->win);
        } else if (tiledCount == 3) {
            ensureRatios(ws.colRatios, 2);
            ensureRatios(ws.rowRatios, 2);
            double cs = ws.colRatios[0] + ws.colRatios[1];
            double rs = ws.rowRatios[0] + ws.rowRatios[1];
            int masterW = clampi(roundHalfUp(inner.w * ws.colRatios[0] / cs),
                                 10, std::max(10, inner.w - 10));
            int stackH = clampi(roundHalfUp(inner.h * ws.rowRatios[0] / rs),
                                10, std::max(10, inner.h - 10));
            int idx = 0;
            for (Client *tc : ws.tiled) {
                if (tc->monitor != m)
                    continue;
                if (!tc->fullscreen) {
                    if (idx == 0)
                        applyRect(tc, cellRect({inner.x, inner.y, masterW,
                                                inner.h}));
                    else if (idx == 1)
                        applyRect(tc, cellRect({inner.x + masterW, inner.y,
                                                inner.w - masterW, stackH}));
                    else
                        applyRect(tc, cellRect({inner.x + masterW,
                                                inner.y + stackH,
                                                inner.w - masterW,
                                                inner.h - stackH}));
                }
                ++idx;
            }
        } else if (tiledCount > 0) {
            int cols = ceilSqrt(tiledCount);
            int rows = (tiledCount + cols - 1) / cols;
            ensureRatios(ws.colRatios, cols);
            ensureRatios(ws.rowRatios, rows);
            double rowSum = 0;
            for (double v : ws.rowRatios)
                rowSum += v;
            int idx = 0;
            for (Client *tc : ws.tiled) {
                if (tc->monitor != m)
                    continue;
                if (!tc->fullscreen) {
                    int row = idx / cols;
                    int col = idx % cols;
                    int inRow = row == rows - 1 ? tiledCount - row * cols : cols;
                    double colSum = 0;
                    for (int k = 0; k < inRow; ++k)
                        colSum += ws.colRatios[static_cast<size_t>(k)];
                    double beforeX = 0;
                    for (int k = 0; k < col; ++k)
                        beforeX += ws.colRatios[static_cast<size_t>(k)];
                    double beforeY = 0;
                    for (int k = 0; k < row; ++k)
                        beforeY += ws.rowRatios[static_cast<size_t>(k)];
                    int x0 = inner.x + roundHalfUp(inner.w * beforeX / colSum);
                    int x1 = inner.x +
                             roundHalfUp(inner.w *
                                         (beforeX +
                                          ws.colRatios[static_cast<size_t>(col)]) /
                                         colSum);
                    int y0 = inner.y + roundHalfUp(inner.h * beforeY / rowSum);
                    int y1 = inner.y +
                             roundHalfUp(inner.h *
                                         (beforeY +
                                          ws.rowRatios[static_cast<size_t>(row)]) /
                                         rowSum);
                    applyRect(tc, cellRect({x0, y0, std::max(1, x1 - x0),
                                            std::max(1, y1 - y0)}));
                }
                ++idx;
            }
        }
        for (Client *c : clients_) {
            if (!visibleOn(c, m))
                continue;
            if (c->fullscreen)
                applyRect(c, mon.geom);
            else if (c->floating)
                configureFloating(c);
            if (!c->clientHidden)
                mapClient(c);
        }
        for (Client *c : clients_)
            if (visibleOn(c, m) && c->fullscreen)
                XRaiseWindow(dpy_, c->win);
    }
    for (Client *c : desktops_)
        XLowerWindow(dpy_, c->win);
    if (barOn_ && barVisible_) {
        int n = std::min(nmon_, 8);
        for (int m = 0; m < n; ++m)
            if (barWin_[m] != None)
                XRaiseWindow(dpy_, barWin_[m]);
    }
    drawBars();
}

void WM::grabKeys() {
    keycodes_.resize(sizeof(keys) / sizeof(keys[0]));
    for (size_t i = 0; i < keycodes_.size(); ++i) {
        KeyCode kc = XKeysymToKeycode(dpy_, keys[i].keysym);
        keycodes_[i] = kc;
        if (!kc)
            continue;
        for (unsigned int extra : grabExtras)
            XGrabKey(dpy_, kc, keys[i].modifiers | extra, root_, True,
                     GrabModeAsync, GrabModeAsync);
    }
}

void WM::grabButtons() {
    for (unsigned int extra : grabExtras) {
        unsigned int mask = Mod4Mask | extra;
        XGrabButton(dpy_, 1, mask, root_, False,
                    ButtonPressMask | ButtonReleaseMask, GrabModeAsync,
                    GrabModeAsync, None, None);
        XGrabButton(dpy_, 3, mask, root_, False,
                    ButtonPressMask | ButtonReleaseMask, GrabModeAsync,
                    GrabModeAsync, None, None);
    }
}

void WM::applyButtonGrabs(Client *c, bool focused) {
    if (!c)
        return;
    XUngrabButton(dpy_, AnyButton, AnyModifier, c->win);
    if (!focused)
        XGrabButton(dpy_, AnyButton, AnyModifier, c->win, False,
                    ButtonPressMask, GrabModeSync, GrabModeAsync, None, None);
    for (unsigned int extra : grabExtras) {
        unsigned int mask = Mod4Mask | extra;
        XGrabButton(dpy_, 1, mask, c->win, False, ButtonPressMask,
                    GrabModeAsync, GrabModeAsync, None, None);
        XGrabButton(dpy_, 3, mask, c->win, False, ButtonPressMask,
                    GrabModeAsync, GrabModeAsync, None, None);
    }
}

void WM::switchWorkspace(int index) {
    if (index < 0 || index >= nworkspaces || index == curWs())
        return;
    for (int m = 0; m < nmon_; ++m) {
        if (monitors_[m].selws == index) {
            focusMonitor(m - selmon_);
            return;
        }
    }
    monitors_[selmon_].selws = index;
    for (Client *c : clients_)
        if (c->workspace == index)
            c->monitor = selmon_;
    focused_ = workspaceFocus(index);
    updateDesktopProperties();
    updateWorkarea(false);
    layout();
    setFocus(focused_, true);
}

void WM::focusMonitor(int delta) {
    if (nmon_ <= 1)
        return;
    int m = (selmon_ + delta) % nmon_;
    if (m < 0)
        m += nmon_;
    selmon_ = m;
    Client *target = monitors_[m].focused;
    if (!isManaged(target) || target->workspace != monitors_[m].selws ||
        target->monitor != m)
        target = workspaceFocus(monitors_[m].selws);
    setFocus(target, true);
    int x = target ? target->x + target->w / 2
                   : monitors_[m].geom.x + monitors_[m].geom.w / 2;
    int y = target ? target->y + target->h / 2
                   : monitors_[m].geom.y + monitors_[m].geom.h / 2;
    XWarpPointer(dpy_, None, root_, 0, 0, 0, 0, x, y);
    updateDesktopProperties();
    updateWorkarea(false);
}

void WM::sendToMonitor(int delta) {
    Client *c = focused_;
    if (!c || nmon_ <= 1)
        return;
    int target = (c->monitor + delta) % nmon_;
    if (target < 0)
        target += nmon_;
    if (target == c->monitor)
        return;
    bool wasTiled = isTiled(c);
    removeTiled(c);
    clearStaleRefs(c);
    c->monitor = target;
    c->workspace = monitors_[target].selws;
    if (wasTiled)
        insertTiled(c);
    long ws = c->workspace;
    XChangeProperty(dpy_, c->win, aWmDesktop, XA_CARDINAL, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&ws), 1);
    layout();
    focused_ = workspaceFocus(curWs());
    setFocus(focused_, true);
}

void WM::sendToWorkspace(Client *c, int index) {
    if (!c || index < 0 || index >= nworkspaces || index == c->workspace)
        return;
    int oldWs = c->workspace;
    bool wasFocused = focused_ == c;
    bool wasTiled = isTiled(c);
    removeTiled(c);
    clearStaleRefs(c);
    int tm = c->monitor;
    for (int m = 0; m < nmon_; ++m)
        if (monitors_[m].selws == index)
            tm = m;
    c->workspace = index;
    c->monitor = tm;
    if (wasTiled)
        insertTiled(c);
    long ws = index;
    XChangeProperty(dpy_, c->win, aWmDesktop, XA_CARDINAL, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&ws), 1);
    if (oldWs == curWs()) {
        hideClient(c);
        layout();
        if (wasFocused) {
            focused_ = workspaceFocus(curWs());
            setFocus(focused_, true);
        }
    } else {
        layout();
    }
    updateDesktopProperties();
}

void WM::toggleFloating(Client *c) {
    if (!c || c->fullscreen)
        return;
    if (c->floating) {
        c->floating = false;
        insertTiled(c);
    } else {
        removeTiled(c);
        c->floating = true;
        Rect wa = computeWorkarea(monitors_[c->monitor]);
        if (c->w < minsize || c->h < minsize) {
            c->w = static_cast<int>(wa.w * floatfrac);
            c->h = static_cast<int>(wa.h * floatfrac);
            c->x = wa.x + std::max(0, (wa.w - c->w) / 2);
            c->y = wa.y + std::max(0, (wa.h - c->h) / 2);
        }
    }
    layout();
    setFocus(c, true);
}

void WM::toggleFullscreen(Client *c) {
    if (!c)
        return;
    c->fullscreen = !c->fullscreen;
    applyFullscreenState(c);
    layout();
    setFocus(c, true);
    XRaiseWindow(dpy_, c->win);
}

void WM::toggleMonocle() {
    Workspace &ws = workspaces_[static_cast<size_t>(curWs())];
    ws.monocle = !ws.monocle;
    layout();
}

void WM::cycleWindowState() {
    Client *c = focused_;
    if (!c)
        return;
    if (c->fullscreen) {
        c->fullscreen = false;
        applyFullscreenState(c);
        if (c->floating) {
            c->floating = false;
            insertTiled(c);
        }
        layout();
        setFocus(c, true);
    } else if (c->floating) {
        toggleFullscreen(c);
    } else {
        toggleFloating(c);
    }
}

void WM::cycleFocus() {
    int count = 0;
    int idx = -1;
    for (Client *c : clients_) {
        if (!visibleOn(c, selmon_))
            continue;
        if (c == focused_)
            idx = count;
        ++count;
    }
    if (count == 0)
        return;
    int want = (idx + 1) % count;
    int i = 0;
    for (Client *c : clients_) {
        if (!visibleOn(c, selmon_))
            continue;
        if (i == want) {
            setFocus(c, true);
            return;
        }
        ++i;
    }
}

Client *WM::directionalNeighbour(Client *from, Direction dir) const {
    if (!from)
        return nullptr;
    int fromCx = from->x + from->w / 2;
    int fromCy = from->y + from->h / 2;
    Client *best = nullptr;
    long bestTier = 2;
    long bestPrimary = 0;
    long bestPerp = 0;
    for (Client *c : clients_) {
        if (c == from || c->workspace != from->workspace ||
            c->monitor != from->monitor)
            continue;
        int cx = c->x + c->w / 2;
        int cy = c->y + c->h / 2;
        long primary = 0;
        long perp = 0;
        long overlap = 0;
        switch (dir) {
        case Direction::Right:
            if (cx <= fromCx)
                continue;
            primary = cx - fromCx;
            perp = std::abs(cy - fromCy);
            overlap = std::min(from->y + from->h, c->y + c->h) -
                      std::max(from->y, c->y);
            break;
        case Direction::Left:
            if (cx >= fromCx)
                continue;
            primary = fromCx - cx;
            perp = std::abs(cy - fromCy);
            overlap = std::min(from->y + from->h, c->y + c->h) -
                      std::max(from->y, c->y);
            break;
        case Direction::Down:
            if (cy <= fromCy)
                continue;
            primary = cy - fromCy;
            perp = std::abs(cx - fromCx);
            overlap = std::min(from->x + from->w, c->x + c->w) -
                      std::max(from->x, c->x);
            break;
        case Direction::Up:
            if (cy >= fromCy)
                continue;
            primary = fromCy - cy;
            perp = std::abs(cx - fromCx);
            overlap = std::min(from->x + from->w, c->x + c->w) -
                      std::max(from->x, c->x);
            break;
        }
        long tier = overlap > 0 ? 0 : 1;
        bool better = !best || tier < bestTier ||
                      (tier == bestTier &&
                       (primary < bestPrimary ||
                        (primary == bestPrimary && perp < bestPerp)));
        if (better) {
            best = c;
            bestTier = tier;
            bestPrimary = primary;
            bestPerp = perp;
        }
    }
    return best;
}

Client *WM::monocleNeighbour(Client *from, Direction dir) const {
    if (!from || from->floating || from->fullscreen || from->workspace < 0 ||
        from->workspace >= static_cast<int>(workspaces_.size()))
        return nullptr;
    const Workspace &ws = workspaces_[static_cast<size_t>(from->workspace)];
    if (!ws.monocle)
        return nullptr;
    int idx = tiledIndex(from);
    int size = static_cast<int>(ws.tiled.size());
    if (idx < 0 || size < 2)
        return nullptr;
    int step = (dir == Direction::Right || dir == Direction::Down) ? 1 : -1;
    for (int k = 1; k < size; ++k) {
        int pos = (idx + step * k) % size;
        if (pos < 0)
            pos += size;
        Client *cand = ws.tiled[static_cast<size_t>(pos)];
        if (cand->monitor == from->monitor && !cand->fullscreen)
            return cand;
    }
    return nullptr;
}

void WM::focusDirection(Direction dir) {
    if (!focused_)
        return;
    Client *n = directionalNeighbour(focused_, dir);
    if (!n)
        n = monocleNeighbour(focused_, dir);
    if (n)
        setFocus(n, true);
}

void WM::moveWindow(Direction dir) {
    Client *c = focused_;
    if (!c || c->fullscreen || !c->floating)
        return;
    switch (dir) {
    case Direction::Left:
        c->x -= movepx;
        break;
    case Direction::Right:
        c->x += movepx;
        break;
    case Direction::Up:
        c->y -= movepx;
        break;
    case Direction::Down:
        c->y += movepx;
        break;
    }
    Rect wa = computeWorkarea(monitors_[c->monitor]);
    c->x = clampi(c->x, wa.x, wa.x + wa.w - c->w);
    c->y = clampi(c->y, wa.y, wa.y + wa.h - c->h);
    applyRect(c, {c->x, c->y, c->w, c->h});
}

void WM::manualMove(Direction dir) {
    Client *c = focused_;
    if (!c || c->fullscreen)
        return;
    if (!c->floating)
        toggleFloating(c);
    moveWindow(dir);
}

void WM::swapDirection(Direction dir) {
    if (!focused_ || focused_->fullscreen)
        return;
    Client *a = focused_;
    if (a->floating) {
        moveWindow(dir);
        return;
    }
    Client *b = directionalNeighbour(a, dir);
    if (!b)
        b = monocleNeighbour(a, dir);
    if (!b || b->fullscreen)
        return;
    if (!b->floating) {
        int ia = tiledIndex(a);
        int ib = tiledIndex(b);
        if (ia < 0 || ib < 0)
            return;
        Workspace &ws = workspaces_[static_cast<size_t>(a->workspace)];
        std::swap(ws.tiled[static_cast<size_t>(ia)],
                  ws.tiled[static_cast<size_t>(ib)]);
    } else {
        int ia = tiledIndex(a);
        if (ia < 0)
            return;
        Workspace &ws = workspaces_[static_cast<size_t>(a->workspace)];
        Rect saved{b->x, b->y, b->w, b->h};
        ws.tiled[static_cast<size_t>(ia)] = b;
        b->floating = false;
        a->floating = true;
        a->x = saved.x;
        a->y = saved.y;
        a->w = saved.w;
        a->h = saved.h;
    }
    layout();
    setFocus(a, true);
}

void WM::closeClient(Client *c) {
    if (!c)
        return;
    if (propHasAtom(dpy_, c->win, aProtocols, aDeleteWindow)) {
        XEvent ev{};
        ev.xclient.type = ClientMessage;
        ev.xclient.window = c->win;
        ev.xclient.message_type = aProtocols;
        ev.xclient.format = 32;
        ev.xclient.data.l[0] = static_cast<long>(aDeleteWindow);
        ev.xclient.data.l[1] = static_cast<long>(CurrentTime);
        XSendEvent(dpy_, c->win, False, NoEventMask,
                   reinterpret_cast<XEvent *>(&ev));
    } else {
        XKillClient(dpy_, c->win);
    }
}

void WM::handleKey(const XKeyEvent &ev) {
    const unsigned int cleaned = ev.state & ~(LockMask | Mod2Mask);
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); ++i) {
        const Keybind &kb = keys[i];
        if ((kb.modifiers & ~(LockMask | Mod2Mask)) != cleaned)
            continue;
        KeyCode kc = i < keycodes_.size()
                         ? keycodes_[i]
                         : XKeysymToKeycode(dpy_, kb.keysym);
        if (!kc || kc != ev.keycode)
            continue;
        switch (kb.action) {
        case Action::Spawn:
            spawnShellCommand(kb.cmd);
            break;
        case Action::CloseWindow:
            closeClient(focused_);
            break;
        case Action::ToggleFloating:
            toggleFloating(focused_);
            break;
        case Action::ToggleFullscreen:
            toggleFullscreen(focused_);
            break;
        case Action::CycleWindowState:
            cycleWindowState();
            break;
        case Action::CycleFocus:
            cycleFocus();
            break;
        case Action::FocusMonNext:
            focusMonitor(1);
            break;
        case Action::FocusMonPrev:
            focusMonitor(-1);
            break;
        case Action::SendMonNext:
            sendToMonitor(1);
            break;
        case Action::SendMonPrev:
            sendToMonitor(-1);
            break;
        case Action::FocusLeft:
            focusDirection(Direction::Left);
            break;
        case Action::FocusRight:
            focusDirection(Direction::Right);
            break;
        case Action::FocusUp:
            focusDirection(Direction::Up);
            break;
        case Action::FocusDown:
            focusDirection(Direction::Down);
            break;
        case Action::SwapLeft:
            swapDirection(Direction::Left);
            break;
        case Action::SwapRight:
            swapDirection(Direction::Right);
            break;
        case Action::SwapUp:
            swapDirection(Direction::Up);
            break;
        case Action::SwapDown:
            swapDirection(Direction::Down);
            break;
        case Action::SwitchWorkspace:
            switchWorkspace(kb.arg);
            break;
        case Action::MoveToWorkspace:
            sendToWorkspace(focused_, kb.arg);
            break;
        case Action::Quit:
            running_ = false;
            break;
        case Action::MoveLeft:
            manualMove(Direction::Left);
            break;
        case Action::MoveRight:
            manualMove(Direction::Right);
            break;
        case Action::MoveUp:
            manualMove(Direction::Up);
            break;
        case Action::MoveDown:
            manualMove(Direction::Down);
            break;
        case Action::ResizeLeft:
            resizeWindow(Direction::Left);
            break;
        case Action::ResizeRight:
            resizeWindow(Direction::Right);
            break;
        case Action::ResizeUp:
            resizeWindow(Direction::Up);
            break;
        case Action::ResizeDown:
            resizeWindow(Direction::Down);
            break;
        case Action::ToggleBar:
            toggleBar();
            break;
        case Action::ToggleMonocle:
            toggleMonocle();
            break;
        }
        return;
    }
}

void WM::handleButtonPress(const XButtonEvent &ev) {
    int bm = barMonitor(ev.window);
    if (bm < 0)
        bm = barMonitor(ev.subwindow);
    if (bm >= 0) {
        int wi = barTagAt(bm, ev.x);
        if (wi >= 0) {
            if (ev.button == 1)
                switchWorkspace(wi);
            else if (ev.button == 3)
                sendToWorkspace(focused_, wi);
        } else if (ev.button == 1 && bm != selmon_) {
            focusMonitor(bm - selmon_);
        }
        return;
    }
    Client *c = clientForWindow(ev.subwindow);
    if (!c)
        c = findClient(ev.window);
    if (dragMode_ != DragMode::Idle)
        return;
    if (!(ev.state & Mod4Mask)) {
        if (c) {
            if (c != focused_)
                setFocus(c, c->floating);
            XAllowEvents(dpy_, ReplayPointer, CurrentTime);
        }
        return;
    }
    if (!c || c->fullscreen)
        return;
    DragMode mode;
    if (ev.button == 1)
        mode = DragMode::Move;
    else if (ev.button == 3)
        mode = DragMode::Resize;
    else
        return;
    dragMode_ = mode;
    setFocus(c, true);
    bool anchorLeft = ev.x_root < c->x + c->w / 2;
    bool anchorTop = ev.y_root < c->y + c->h / 2;
    if (!c->floating)
        toggleFloating(c);
    dragClient_ = c;
    dragStartX_ = ev.x_root;
    dragStartY_ = ev.y_root;
    dragOrigX_ = c->x;
    dragOrigY_ = c->y;
    dragOrigW_ = c->w;
    dragOrigH_ = c->h;
    dragAnchorLeft_ = anchorLeft;
    dragAnchorTop_ = anchorTop;
    Cursor dragCursor = dragMode_ == DragMode::Move ? cursorMove_ : cursorResize_;
    if (dragCursor == None)
        dragCursor = cursorDefault_;
    int grabRes = -1;
    for (int attempt = 0; attempt < 2 && grabRes != GrabSuccess; ++attempt) {
        if (attempt)
            XAllowEvents(dpy_, ReplayPointer, CurrentTime);
        grabRes = XGrabPointer(dpy_, root_, False,
                               PointerMotionMask | ButtonReleaseMask,
                               GrabModeAsync, GrabModeAsync, None, dragCursor,
                               CurrentTime);
    }
    if (grabRes != GrabSuccess)
        cancelDrag();
}

void WM::handleMotionNotify(const XMotionEvent &ev) {
    if (dragMode_ == DragMode::Idle || !dragClient_)
        return;
    if (!isManaged(dragClient_)) {
        cancelDrag();
        return;
    }
    Client *c = dragClient_;
    int mi = c->monitor >= 0 && c->monitor < nmon_ ? c->monitor : selmon_;
    Rect wa = computeWorkarea(monitors_[mi]);
    int dx = ev.x_root - dragStartX_;
    int dy = ev.y_root - dragStartY_;
    if (dragMode_ == DragMode::Move) {
        c->x = clampi(dragOrigX_ + dx, wa.x, wa.x + wa.w - c->w);
        c->y = clampi(dragOrigY_ + dy, wa.y, wa.y + wa.h - c->h);
    } else {
        int newW = clampi(dragAnchorLeft_ ? dragOrigW_ - dx : dragOrigW_ + dx,
                          1, wa.w);
        int newH = clampi(dragAnchorTop_ ? dragOrigH_ - dy : dragOrigH_ + dy,
                          1, wa.h);
        int nx = dragAnchorLeft_ ? dragOrigX_ + dragOrigW_ - newW : dragOrigX_;
        int ny = dragAnchorTop_ ? dragOrigY_ + dragOrigH_ - newH : dragOrigY_;
        c->w = newW;
        c->h = newH;
        c->x = clampi(nx, wa.x, wa.x + wa.w - newW);
        c->y = clampi(ny, wa.y, wa.y + wa.h - newH);
    }
    applyRect(c, {c->x, c->y, c->w, c->h});
}

void WM::handleButtonRelease(const XButtonEvent &) { cancelDrag(); }

Client *WM::clientForWindow(Window win) const {
    Window w = win;
    while (w != None && w != root_) {
        if (Client *c = findClient(w))
            return c;
        Window rootRet = None;
        Window parentRet = None;
        Window *children = nullptr;
        unsigned int nchildren = 0;
        if (!XQueryTree(dpy_, w, &rootRet, &parentRet, &children, &nchildren))
            break;
        if (children)
            XFree(children);
        if (parentRet == None || parentRet == w)
            break;
        w = parentRet;
    }
    return nullptr;
}

void WM::updateSupported() {
    Atom supported[] = {
        aSupporting, aSupported, aClientList, aClientListStacking,
        aActiveWindow, aWorkarea, aCurrentDesktop, aNumberOfDesktops,
        aDesktopNames, aWmName, aWmDesktop, aWmStrut, aWmStrutPartial,
        aWindowType, aTypeDock, aTypeDesktop, aTypeDialog, aState,
        aStateFullscreen, aStateFocused, aStateAbove, aStateHidden,
        aCloseWindow};
    XChangeProperty(dpy_, root_, aSupported, XA_ATOM, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(supported),
                    static_cast<int>(sizeof(supported) / sizeof(supported[0])));
}

void WM::updateDesktopProperties() {
    long n = nworkspaces;
    XChangeProperty(dpy_, root_, aNumberOfDesktops, XA_CARDINAL, 32,
                    PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&n), 1);
    long cur = curWs();
    XChangeProperty(dpy_, root_, aCurrentDesktop, XA_CARDINAL, 32,
                    PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&cur), 1);
    char names[1024];
    int len = 0;
    for (int i = 0; i < nworkspaces; ++i) {
        char tag[128];
        int tl = tagLabel(i, tag, sizeof(tag));
        if (len + tl + 1 > static_cast<int>(sizeof(names)))
            break;
        std::memcpy(names + len, tag, static_cast<size_t>(tl));
        len += tl;
        names[len++] = '\0';
    }
    XChangeProperty(dpy_, root_, aDesktopNames, aUtf8, 8, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(names), len);
}

void WM::updateClientList() {
    std::vector<Window> wins;
    wins.reserve(clients_.size());
    for (Client *c : clients_)
        wins.push_back(c->win);
    const unsigned char *data =
        reinterpret_cast<const unsigned char *>(wins.data());
    int n = static_cast<int>(wins.size());
    XChangeProperty(dpy_, root_, aClientList, XA_WINDOW, 32, PropModeReplace,
                    data, n);
    XChangeProperty(dpy_, root_, aClientListStacking, XA_WINDOW, 32,
                    PropModeReplace, data, n);
}

void WM::updateActiveWindow() {
    Window active = focused_ ? focused_->win : None;
    XChangeProperty(dpy_, root_, aActiveWindow, XA_WINDOW, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&active), 1);
}

Rect WM::computeWorkarea(const Monitor &mon) const {
    long left = 0, right = 0, top = 0, bottom = 0;
    int mx0 = mon.geom.x, mx1 = mon.geom.x + mon.geom.w;
    int my0 = mon.geom.y, my1 = mon.geom.y + mon.geom.h;
    for (const Client *d : docks_) {
        if (d->strut[5] >= my0 && d->strut[4] < my1)
            left = std::max(left, d->strut[0]);
        if (d->strut[7] >= my0 && d->strut[6] < my1)
            right = std::max(right, d->strut[1]);
        if (d->strut[9] >= mx0 && d->strut[8] < mx1)
            top = std::max(top, d->strut[2]);
        if (d->strut[11] >= mx0 && d->strut[10] < mx1)
            bottom = std::max(bottom, d->strut[3]);
    }
    if (barOn_ && barVisible_) {
        if (barTop_)
            top = std::max(top, static_cast<long>(barH_));
        else
            bottom = std::max(bottom, static_cast<long>(barH_));
    }
    Rect r;
    r.x = mon.geom.x + static_cast<int>(left);
    r.y = mon.geom.y + static_cast<int>(top);
    r.w = mon.geom.w - static_cast<int>(left + right);
    r.h = mon.geom.h - static_cast<int>(top + bottom);
    if (r.w < 1)
        r.w = mon.geom.w;
    if (r.h < 1)
        r.h = mon.geom.h;
    return r;
}

void WM::updateWorkarea(bool relayout) {
    Rect wa = computeWorkarea(monitors_[selmon_]);
    std::vector<long> values;
    values.reserve(static_cast<size_t>(std::max(0, nworkspaces)) * 4);
    for (int i = 0; i < nworkspaces; ++i) {
        values.push_back(wa.x);
        values.push_back(wa.y);
        values.push_back(wa.w);
        values.push_back(wa.h);
    }
    XChangeProperty(dpy_, root_, aWorkarea, XA_CARDINAL, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(values.data()),
                    static_cast<int>(values.size()));
    if (relayout)
        layout();
}

void WM::readStrut(Client *c) {
    for (int i = 0; i < 12; ++i)
        c->strut[i] = 0;
    c->strut[5] = screenH_;
    c->strut[7] = screenH_;
    c->strut[9] = screenW_;
    c->strut[11] = screenW_;
    long v[12] = {};
    int n = propValues(dpy_, c->win, aWmStrutPartial, XA_CARDINAL, v, 12);
    if (n < 4)
        n = propValues(dpy_, c->win, aWmStrut, XA_CARDINAL, v, 4);
    for (int i = 0; i < n && i < 12; ++i)
        c->strut[i] = v[i];
}

void WM::updateNetState(Client *c) {
    if (!c)
        return;
    Atom states[4];
    int n = 0;
    if (c->fullscreen)
        states[n++] = aStateFullscreen;
    if (c == focused_)
        states[n++] = aStateFocused;
    if (c->floating && !c->fullscreen)
        states[n++] = aStateAbove;
    if (c->clientHidden)
        states[n++] = aStateHidden;
    XChangeProperty(dpy_, c->win, aState, XA_ATOM, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(states), n);
}

void WM::applyFullscreenState(Client *c) {
    unsigned int bw =
        c->fullscreen ? 0u : static_cast<unsigned int>(borderpx);
    XSetWindowBorderWidth(dpy_, c->win, bw);
    long hints[5] = {2, 0, c->fullscreen ? 0 : 1, 0, 0};
    XChangeProperty(dpy_, c->win, aMotifHints, XA_CARDINAL, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(hints), 5);
    updateNetState(c);
}

void WM::handleClientMessage(const XClientMessageEvent &ev) {
    if (ev.format != 32)
        return;
    long action = ev.data.l[0];
    auto subject = [&]() -> Client * {
        if (Client *c = findClient(ev.window))
            return c;
        return findClient(static_cast<Window>(ev.data.l[2]));
    };
    if (ev.message_type == aActiveWindow) {
        Client *c = subject();
        if (c) {
            if (c->workspace != curWs())
                switchWorkspace(c->workspace);
            c->clientHidden = false;
            if (visibleOn(c, c->monitor))
                mapClient(c);
            setFocus(c, true);
        }
        return;
    }
    if (ev.message_type == aCurrentDesktop) {
        switchWorkspace(static_cast<int>(action));
        return;
    }
    if (ev.message_type == aCloseWindow) {
        closeClient(subject());
        return;
    }
    if (ev.message_type == aWmDesktop) {
        Client *c = findClient(ev.window);
        if (c)
            sendToWorkspace(c, static_cast<int>(action));
        return;
    }
    if (ev.message_type == aState) {
        Client *c = findClient(ev.window);
        if (!c)
            return;
        for (int i = 1; i <= 2; ++i) {
            if (ev.data.l[i] == static_cast<long>(aStateFullscreen)) {
                bool want = action == 2 ? !c->fullscreen : action == 1;
                if (want != c->fullscreen)
                    toggleFullscreen(c);
            }
            if (ev.data.l[i] == static_cast<long>(aStateHidden)) {
                bool want = action == 2 ? !c->clientHidden : action == 1;
                if (want != c->clientHidden) {
                    c->clientHidden = want;
                    if (want)
                        hideClient(c);
                    else if (visibleOn(c, c->monitor))
                        mapClient(c);
                    updateNetState(c);
                }
            }
        }
    }
}

void WM::handlePropertyNotify(const XPropertyEvent &ev) {
    if (ev.window == checkWin_)
        return;
    if (ev.window == root_) {
        if (ev.atom == XA_WM_NAME || ev.atom == aWmName) {
            readBarStatus();
            drawBars();
        }
        return;
    }
    if (Client *x = findDesktop(ev.window)) {
        if (ev.atom == aWindowType) {
            if (!isDesktopWindow(x->win)) {
                auto it = std::find(desktops_.begin(), desktops_.end(), x);
                if (it != desktops_.end())
                    desktops_.erase(it);
                delete x;
                manage(ev.window);
            } else {
                XLowerWindow(dpy_, x->win);
            }
        }
        return;
    }
    if (Client *d = findDock(ev.window)) {
        if (ev.atom == aWmStrut || ev.atom == aWmStrutPartial) {
            readStrut(d);
            updateWorkarea(true);
        }
        return;
    }
    Client *c = findClient(ev.window);
    if (!c)
        return;
    if (ev.atom == aWmState) {
        long v = propLong(dpy_, c->win, aWmState, XA_CARDINAL);
        if (v == 0 || v == 3)
            c->clientHidden = true;
        else if (v == 1)
            c->clientHidden = false;
        if (!c->clientHidden && visibleOn(c, c->monitor))
            mapClient(c);
        return;
    }
    if (ev.atom == aState) {
        bool has = propHasAtom(dpy_, c->win, aState, aStateFullscreen);
        if (has != c->fullscreen) {
            toggleFullscreen(c);
            return;
        }
        bool hasHidden = propHasAtom(dpy_, c->win, aState, aStateHidden);
        if (hasHidden != c->clientHidden) {
            c->clientHidden = hasHidden;
            if (hasHidden)
                hideClient(c);
            else if (visibleOn(c, c->monitor))
                mapClient(c);
        }
        return;
    }
    if (ev.atom == aTransientFor) {
        c->transientFor =
            static_cast<Window>(propLong(dpy_, c->win, aTransientFor, XA_WINDOW));
        if (c->transientFor != None && findClient(c->transientFor) &&
            !c->floating && !c->fullscreen && isTiled(c))
            toggleFloating(c);
        return;
    }
    if (ev.atom == aWmDesktop) {
        long v = propLong(dpy_, c->win, aWmDesktop, XA_CARDINAL);
        if (v >= 0 && v < nworkspaces && static_cast<int>(v) != c->workspace)
            sendToWorkspace(c, static_cast<int>(v));
        return;
    }
    if (ev.atom == XA_WM_NAME || ev.atom == aWmName) {
        refreshTitle(c);
        drawBars();
        return;
    }
    if (ev.atom == aWindowType) {
        auto detach = [this](Client *client) {
            removeTiled(client);
            clearStaleRefs(client);
            auto it = std::find(clients_.begin(), clients_.end(), client);
            if (it != clients_.end())
                clients_.erase(it);
            if (focused_ == client)
                focused_ = nullptr;
        };
        if (isDesktopWindow(c->win)) {
            detach(c);
            c->floating = false;
            c->fullscreen = false;
            XSetWindowBorderWidth(dpy_, c->win, 0);
            desktops_.push_back(c);
            updateClientList();
            layout();
            XMapWindow(dpy_, c->win);
            XLowerWindow(dpy_, c->win);
            setFocus(workspaceFocus(curWs()), true);
        } else if (isDockWindow(c->win)) {
            detach(c);
            c->floating = false;
            XSetWindowBorderWidth(dpy_, c->win, 0);
            readStrut(c);
            docks_.push_back(c);
            updateClientList();
            updateWorkarea(true);
            setFocus(workspaceFocus(curWs()), true);
        }
    }
}

int WM::barTextW(const char *s, int n) const {
    if (!s || n <= 0)
        return 0;
#ifdef USE_XFT
    if (barXftFont_) {
        XGlyphInfo ext{};
        XftTextExtentsUtf8(dpy_, barXftFont_,
                           reinterpret_cast<const FcChar8 *>(s), n, &ext);
        return ext.xOff;
    }
#endif
    if (barFont_)
        return XTextWidth(barFont_, s, n);
    return n * 8;
}

int WM::barLrpad() const {
#ifdef USE_XFT
    if (barXftFont_)
        return barXftFont_->ascent + barXftFont_->descent;
#endif
    return barFont_ ? barFont_->ascent + barFont_->descent : 0;
}

int WM::barTagWidth(int i) const {
    char tag[128];
    int len = tagLabel(i, tag, sizeof(tag));
    return barTextW(tag, len) + barLrpad();
}

bool WM::isBarWindow(Window win) const {
    for (int i = 0; i < 8; ++i)
        if (barWin_[i] != None && barWin_[i] == win)
            return true;
    return false;
}

int WM::barMonitor(Window win) const {
    for (int i = 0; i < 8; ++i)
        if (barWin_[i] != None && barWin_[i] == win)
            return i;
    return -1;
}

int WM::barTagAt(int, int x) const {
    if (x < 0)
        return -1;
    for (int i = 0; i < nworkspaces; ++i) {
        int tw = barTagWidth(i);
        if (x < tw)
            return i;
        x -= tw;
    }
    return -1;
}

void WM::setupBar() {
    if (barpos == 0)
        return;
    barOn_ = true;
    barTop_ = barpos != 2;
    barVisible_ = true;
    Colormap cmap = DefaultColormap(dpy_, screen_);
    barBg_ = allocColor(dpy_, cmap, col_bar_bg);
    barFg_ = allocColor(dpy_, cmap, col_bar_fg);
    barSelBg_ = allocColor(dpy_, cmap, col_bar_selbg);
    barSelFg_ = allocColor(dpy_, cmap, col_bar_selfg);
    barLine_ = allocColor(dpy_, cmap, col_bar_line);
    bool blank = true;
    for (const char *p = barfont; *p; ++p)
        if (*p != ' ' && *p != '\t')
            blank = false;
    bool pattern = !blank && (std::strchr(barfont, ':') != nullptr ||
                              std::strchr(barfont, ' ') != nullptr);
#ifdef USE_XFT
    if (pattern) {
        barXftFont_ = XftFontOpenName(dpy_, screen_, barfont);
        if (!barXftFont_)
            barXftFont_ = XftFontOpenName(dpy_, screen_, "monospace:size=10");
        if (barXftFont_) {
            Visual *vis = DefaultVisual(dpy_, screen_);
            barXft_ = XftColorAllocName(dpy_, vis, cmap, col_bar_fg, &barFgX_) != 0 &&
                      XftColorAllocName(dpy_, vis, cmap, col_bar_selfg,
                                        &barSelFgX_) != 0;
            if (!barXft_) {
                XftFontClose(dpy_, barXftFont_);
                barXftFont_ = nullptr;
            }
        }
    }
#endif
    if (!blank && !pattern)
        barFont_ = XLoadQueryFont(dpy_, barfont);
    bool haveFont = barFont_ != nullptr;
#ifdef USE_XFT
    haveFont = haveFont || barXftFont_ != nullptr;
#endif
    static const char *fallbacks[] = {
        "fixed",
        "-misc-fixed-medium-r-normal--13-120-75-75-C-70-iso8859-1",
        "6x13"};
    for (const char *name : fallbacks) {
        if (haveFont)
            break;
        barFont_ = XLoadQueryFont(dpy_, name);
        haveFont = barFont_ != nullptr;
    }
#ifdef USE_XFT
    if (!barXftFont_ && !barFont_) {
        barOn_ = false;
        return;
    }
    int fh = barXftFont_ ? barXftFont_->ascent + barXftFont_->descent
                         : barFont_->ascent + barFont_->descent;
#else
    if (!barFont_) {
        barOn_ = false;
        return;
    }
    int fh = barFont_->ascent + barFont_->descent;
#endif
    int pad = std::max(0, barpad);
    barH_ = barheight > 0 ? barheight : fh + 2 * pad;
    if (barH_ < fh)
        barH_ = fh;
    if (barH_ < 8)
        barH_ = 8;
    barH_ += std::max(0, barlineheight);
    XGCValues vals{};
    vals.foreground = barFg_;
    vals.background = barBg_;
    barGC_ = XCreateGC(dpy_, root_, GCForeground | GCBackground, &vals);
    if (barFont_)
        XSetFont(dpy_, barGC_, barFont_->fid);
    for (int i = 0; i < 8; ++i)
        barWin_[i] = None;
    readBarStatus();
    layoutBars();
    updateWorkarea(false);
}

void WM::destroyBar() {
    if (!dpy_)
        return;
    for (int i = 0; i < 8; ++i) {
#ifdef USE_XFT
        if (barDraw_[i]) {
            XftDrawDestroy(barDraw_[i]);
            barDraw_[i] = nullptr;
        }
#endif
        if (barWin_[i] != None) {
            XDestroyWindow(dpy_, barWin_[i]);
            barWin_[i] = None;
        }
    }
    if (barGC_) {
        XFreeGC(dpy_, barGC_);
        barGC_ = nullptr;
    }
    if (barFont_) {
        XFreeFont(dpy_, barFont_);
        barFont_ = nullptr;
    }
#ifdef USE_XFT
    if (barXft_) {
        XftColorFree(dpy_, DefaultVisual(dpy_, screen_),
                     DefaultColormap(dpy_, screen_), &barFgX_);
        XftColorFree(dpy_, DefaultVisual(dpy_, screen_),
                     DefaultColormap(dpy_, screen_), &barSelFgX_);
        barXft_ = false;
    }
    if (barXftFont_) {
        XftFontClose(dpy_, barXftFont_);
        barXftFont_ = nullptr;
    }
#endif
}

void WM::updateBarStrut(int m) {
    Window win = m >= 0 && m < 8 ? barWin_[m] : None;
    if (win == None)
        return;
    if (!barVisible_ || !barOn_) {
        XDeleteProperty(dpy_, win, aWmStrutPartial);
        return;
    }
    const Monitor &mon = monitors_[m];
    long v[12] = {};
    if (barTop_) {
        v[2] = barH_;
        v[8] = mon.geom.x;
        v[9] = mon.geom.x + mon.geom.w - 1;
    } else {
        v[3] = barH_;
        v[10] = mon.geom.x;
        v[11] = mon.geom.x + mon.geom.w - 1;
    }
    XChangeProperty(dpy_, win, aWmStrutPartial, XA_CARDINAL, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(v), 12);
}

void WM::layoutBars() {
    if (!barOn_)
        return;
    int n = std::min(nmon_, 8);
    for (int m = 0; m < n; ++m) {
        Rect br = barRect(m);
        if (barWin_[m] == None) {
            XSetWindowAttributes attrs{};
            attrs.override_redirect = True;
            attrs.background_pixel = barBg_;
            attrs.event_mask = ExposureMask | ButtonPressMask;
            barWin_[m] = XCreateWindow(
                dpy_, root_, br.x, br.y, static_cast<unsigned int>(br.w),
                static_cast<unsigned int>(barH_), 0, CopyFromParent,
                InputOutput, CopyFromParent,
                CWOverrideRedirect | CWBackPixel | CWEventMask, &attrs);
            XStoreName(dpy_, barWin_[m], "mwm-bar");
            char resName[] = "mwm-bar";
            char resClass[] = "MwmBar";
            XClassHint hint{};
            hint.res_name = resName;
            hint.res_class = resClass;
            XSetClassHint(dpy_, barWin_[m], &hint);
            XChangeProperty(dpy_, barWin_[m], aWindowType, XA_ATOM, 32,
                            PropModeReplace,
                            reinterpret_cast<const unsigned char *>(&aTypeDock),
                            1);
            Atom sticky = XInternAtom(dpy_, "_NET_WM_STATE_STICKY", False);
            Atom states[2] = {sticky, aStateAbove};
            XChangeProperty(dpy_, barWin_[m], aState, XA_ATOM, 32,
                            PropModeReplace,
                            reinterpret_cast<const unsigned char *>(states), 2);
#ifdef USE_XFT
            if (barXftFont_)
                barDraw_[m] =
                    XftDrawCreate(dpy_, barWin_[m], DefaultVisual(dpy_, screen_),
                                  DefaultColormap(dpy_, screen_));
#endif
        }
        XMoveResizeWindow(dpy_, barWin_[m], br.x, br.y,
                          static_cast<unsigned int>(br.w),
                          static_cast<unsigned int>(barH_));
        if (barVisible_) {
            XMapWindow(dpy_, barWin_[m]);
            XRaiseWindow(dpy_, barWin_[m]);
        } else {
            XUnmapWindow(dpy_, barWin_[m]);
        }
        updateBarStrut(m);
    }
    for (int m = n; m < 8; ++m) {
        if (barWin_[m] != None) {
#ifdef USE_XFT
            if (barDraw_[m]) {
                XftDrawDestroy(barDraw_[m]);
                barDraw_[m] = nullptr;
            }
#endif
            XDestroyWindow(dpy_, barWin_[m]);
            barWin_[m] = None;
        }
    }
    drawBars();
}

void WM::drawBar(int m) {
    if (!barOn_ || !barVisible_ || m < 0 || m >= 8 || barWin_[m] == None ||
        !barGC_)
        return;
#ifdef USE_XFT
    if (!barFont_ && (!barXftFont_ || !barDraw_[m]))
        return;
#else
    if (!barFont_)
        return;
#endif
    const Monitor &mon = monitors_[m];
    Rect br = barRect(m);
    int w = br.w;
    int h = barH_;
    Window win = barWin_[m];
    int lrpad = barLrpad();
    int lineH = std::min(std::max(0, barlineheight), std::max(0, h - 1));
    int contentH = h - lineH;
#ifdef USE_XFT
    int fontAsc = barXftFont_ ? barXftFont_->ascent : barFont_->ascent;
    int fontDesc = barXftFont_ ? barXftFont_->descent : barFont_->descent;
#else
    int fontAsc = barFont_->ascent;
    int fontDesc = barFont_->descent;
#endif
    int base = (contentH + fontAsc - fontDesc) / 2;
    auto drawText = [&](int tx, const char *s, int len, bool sel) {
        if (len <= 0)
            return;
#ifdef USE_XFT
        if (barXftFont_) {
            XftDrawStringUtf8(barDraw_[m], sel ? &barSelFgX_ : &barFgX_,
                              barXftFont_, tx, base,
                              reinterpret_cast<const FcChar8 *>(s), len);
            return;
        }
#endif
        XSetForeground(dpy_, barGC_, sel ? barSelFg_ : barFg_);
        XSetBackground(dpy_, barGC_, sel ? barSelBg_ : barBg_);
        XDrawImageString(dpy_, win, barGC_, tx, base, s, len);
    };
    XSetForeground(dpy_, barGC_, barBg_);
    XFillRectangle(dpy_, win, barGC_, 0, 0, static_cast<unsigned int>(w),
                   static_cast<unsigned int>(h));
    Client *c = workspaceFocus(mon.selws);
    const char *status = barStatus_[0] ? barStatus_ : "mwm";
    int statusLen = static_cast<int>(std::strlen(status));
    int x = 0;
    for (int i = 0; i < nworkspaces; ++i) {
        char tag[128];
        int len = tagLabel(i, tag, sizeof(tag));
        int tw = barTagWidth(i);
        bool sel = mon.selws == i;
        bool occ = false;
        for (Client *client : clients_)
            if (client->workspace == i) {
                occ = true;
                break;
            }
        if (sel) {
            XSetForeground(dpy_, barGC_, barSelBg_);
            XFillRectangle(dpy_, win, barGC_, x, 0,
                           static_cast<unsigned int>(tw),
                           static_cast<unsigned int>(contentH));
        }
        if (occ && !sel) {
            XSetForeground(dpy_, barGC_, barSelBg_);
            XFillRectangle(dpy_, win, barGC_, x, 0,
                           static_cast<unsigned int>(tw), 2);
        }
        drawText(x + lrpad / 2, tag, len, sel);
        x += tw;
    }
    const char *sym = sym_tiled;
    if (workspaces_[static_cast<size_t>(mon.selws)].monocle)
        sym = sym_monocle;
    else if (c && c->floating)
        sym = sym_floating;
    int symLen = static_cast<int>(std::strlen(sym));
    int symW = barTextW(sym, symLen) + 8;
    XSetForeground(dpy_, barGC_, barSelBg_);
    XFillRectangle(dpy_, win, barGC_, x, 0, static_cast<unsigned int>(symW),
                   static_cast<unsigned int>(contentH));
    drawText(x + 4, sym, symLen, true);
    x += symW;
    int statusMaxW = std::max(0, w - x - lrpad);
    while (statusLen > 0 && barTextW(status, statusLen) > statusMaxW)
        --statusLen;
    statusLen = utf8Boundary(status, statusLen);
    int statusW = barTextW(status, statusLen);
    if (c && c->title[0]) {
        int avail = w - x - statusW - lrpad;
        if (avail > 0) {
            int len = static_cast<int>(std::strlen(c->title));
            int spaceW = barTextW(" ", 1);
            if (spaceW > 0)
                len = std::min(len, avail / spaceW + 1);
            while (len > 0 && barTextW(c->title, len) > avail)
                --len;
            len = utf8Boundary(c->title, len);
            if (len > 0)
                drawText(x + lrpad / 2, c->title, len, false);
        }
    }
    if (statusLen > 0) {
        int sx = std::max(0, w - statusW - lrpad / 2);
        drawText(sx, status, statusLen, false);
    }
    if (lineH > 0) {
        XSetForeground(dpy_, barGC_, barLine_);
        XFillRectangle(dpy_, win, barGC_, 0, static_cast<unsigned int>(contentH),
                       static_cast<unsigned int>(w),
                       static_cast<unsigned int>(lineH));
    }
}

void WM::drawBars() {
    if (!barOn_)
        return;
    int n = std::min(nmon_, 8);
    for (int m = 0; m < n; ++m)
        drawBar(m);
}

void WM::readBarStatus() {
    barStatus_[0] = '\0';
    windowText(dpy_, root_, aWmName, barStatus_,
               static_cast<int>(sizeof(barStatus_)));
}

void WM::toggleBar() {
    if (!barOn_)
        return;
    barVisible_ = !barVisible_;
    layoutBars();
    updateWorkarea(true);
}

Rect WM::barRect(int m) const {
    const Monitor &mon = monitors_[m];
    return {mon.geom.x, barTop_ ? mon.geom.y : mon.geom.y + mon.geom.h - barH_,
            mon.geom.w, barH_};
}

void WM::run() {
    std::signal(SIGCHLD, SIG_IGN);
    setupAtoms();
    setupMonitors();
    setupCheckWindow();
    setupRootProperties();
    setupRootCursor();
    setupRootBackground();
    setupBar();
    grabKeys();
    grabButtons();
    scanExisting();
    layout();
    focused_ = workspaceFocus(curWs());
    setFocus(focused_, true);
    running_ = true;
    while (running_) {
        if (XPending(dpy_) == 0) {
            int fd = ConnectionNumber(dpy_);
            fd_set rf;
            FD_ZERO(&rf);
            FD_SET(fd, &rf);
            select(fd + 1, &rf, nullptr, nullptr, nullptr);
        }
        XEvent ev{};
        XNextEvent(dpy_, &ev);
        if (ev.type == Expose && barMonitor(ev.xexpose.window) >= 0) {
            drawBar(barMonitor(ev.xexpose.window));
            XFlush(dpy_);
            continue;
        }
        if (rrBase_ >= 0 &&
            (ev.type == rrBase_ + RRScreenChangeNotify ||
             ev.type == rrBase_ + RRNotify)) {
            updateMonitors();
            layoutBars();
            layout();
            setFocus(workspaceFocus(curWs()), true);
            XFlush(dpy_);
            continue;
        }
        switch (ev.type) {
        case MapRequest: {
            Window win = ev.xmaprequest.window;
            if (isBarWindow(win))
                break;
            if (Client *c = findClient(win)) {
                c->clientHidden = false;
                if (visibleOn(c, c->monitor))
                    mapClient(c);
            } else if (findDock(win)) {
                XMapWindow(dpy_, win);
            } else if (findDesktop(win)) {
                XMapWindow(dpy_, win);
                XLowerWindow(dpy_, win);
            } else {
                manage(win);
                if (Client *c = findClient(win)) {
                    if (visibleOn(c, c->monitor) && !c->fullscreen)
                        mapClient(c);
                } else if (findDock(win)) {
                    XMapWindow(dpy_, win);
                } else if (findDesktop(win)) {
                    XMapWindow(dpy_, win);
                    XLowerWindow(dpy_, win);
                }
            }
            break;
        }
        case UnmapNotify: {
            Window win = ev.xunmap.window;
            if (isBarWindow(win))
                break;
            if (Client *c = findClient(win)) {
                if (c->pendingUnmaps > 0) {
                    --c->pendingUnmaps;
                    break;
                }
                c->mapped = false;
                c->clientHidden = true;
            } else if (Client *d = findDock(win)) {
                unmanage(d);
            } else if (Client *x = findDesktop(win)) {
                unmanage(x);
            }
            break;
        }
        case DestroyNotify: {
            Window win = ev.xdestroywindow.window;
            if (win == checkWin_)
                break;
            int bm = barMonitor(win);
            if (bm >= 0) {
#ifdef USE_XFT
                if (barDraw_[bm]) {
                    XftDrawDestroy(barDraw_[bm]);
                    barDraw_[bm] = nullptr;
                }
#endif
                barWin_[bm] = None;
                layoutBars();
                break;
            }
            if (Client *c = findClient(win))
                unmanage(c);
            else if (Client *d = findDock(win))
                unmanage(d);
            else if (Client *x = findDesktop(win))
                unmanage(x);
            break;
        }
        case ConfigureRequest:
            if (!isBarWindow(ev.xconfigurerequest.window))
                handleConfigureRequest(ev.xconfigurerequest);
            break;
        case PropertyNotify:
            handlePropertyNotify(ev.xproperty);
            break;
        case ClientMessage:
            handleClientMessage(ev.xclient);
            break;
        case KeyPress:
            handleKey(ev.xkey);
            break;
        case ButtonPress:
            handleButtonPress(ev.xbutton);
            break;
        case MotionNotify:
            handleMotionNotify(ev.xmotion);
            break;
        case ButtonRelease:
            handleButtonRelease(ev.xbutton);
            break;
        default:
            break;
        }
        XFlush(dpy_);
    }
}

}

int main() {
    mwm::WM wm;
    wm.run();
    return 0;
}
