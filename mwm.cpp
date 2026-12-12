
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/cursorfont.h>
#include <X11/Xft/Xft.h>
#include <X11/extensions/Xrandr.h>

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

#ifdef __GLIBC__
#include <malloc.h>
#endif
#ifdef __linux__
#include <sys/mman.h>
#endif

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

enum class FloatingPlacement { KeepPosition, Cascade, Center };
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
    int x = 0;
    int y = 0;
    int w = 100;
    int h = 100;
    int pendingUnmaps = 0;
    bool mapped = false;
    int appliedX = 0;
    int appliedY = 0;
    int appliedW = 0;
    int appliedH = 0;
    int appliedBw = 0;
    bool appliedSet = false;
    long strutLeft = 0;
    long strutRight = 0;
    long strutTop = 0;
    long strutBottom = 0;
    long strutSpan[8] = {};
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
    Pixmap ownRootPixmap_ = None;
    Pixmap adoptedRootPixmap_ = None;
    unsigned long lastBgPixel_ = 0;
    int screenW_ = 0;
    int screenH_ = 0;
    bool running_ = false;

    Atom aNetSupportingWmCheck = None;
    Atom aNetSupported = None;
    Atom aNetClientList = None;
    Atom aNetClientListStacking = None;
    Atom aNetActiveWindow = None;
    Atom aNetWorkarea = None;
    Atom aNetCurrentDesktop = None;
    Atom aNetNumberOfDesktops = None;
    Atom aNetDesktopNames = None;
    Atom aNetWmName = None;
    Atom aNetWmDesktop = None;
    Atom aNetWmStrut = None;
    Atom aNetWmStrutPartial = None;
    Atom aNetWmWindowType = None;
    Atom aNetWmWindowTypeDock = None;
    Atom aNetWmWindowTypeDesktop = None;
    Atom aNetWmWindowTypeDialog = None;
    Atom aXRootPMapId = None;
    Atom aESetRootPMapId = None;
    Atom aNetWmState = None;
    Atom aNetWmStateFullscreen = None;
    Atom aNetWmStateFocused = None;
    Atom aNetWmStateAbove = None;
    Atom aNetCloseWindow = None;
    Atom aUTF8String = None;
    Atom aWmDeleteWindow = None;
    Atom aWmProtocols = None;
    Atom aWmTransientFor = None;
    Atom aMotifWmHints = None;

    Cursor defaultCursor_ = None;
    Cursor moveCursor_ = None;
    Cursor resizeCursor_ = None;
    unsigned long focusedBorderPixel_ = 0;
    unsigned long unfocusedBorderPixel_ = 0;

    std::array<Monitor, 8> monitors_{};
    int nmon_ = 1;
    int selmon_ = 0;
    int rrEventBase_ = -1;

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

    int curWs() const { return monitors_[selmon_].selws; }
    bool visibleOn(Client *c, int m) const {
        return c->monitor == m && monitors_[m].selws == c->workspace;
    }

    void setupRootCursor();
    void setupRootBackground();
    bool adoptRootPixmap();
    Pixmap rootPixmapId(Atom prop) const;
    void publishRootPixmap(unsigned long pixel);
    void ensureRootPixmap();
    unsigned long sampleRootPixel();
    void setupMonitors();
    void updateMonitors();
    Client *clientForWindow(Window win) const;
    bool isManaged(Client *c) const;
    void clearStaleRefs(Client *c);
    void cancelDrag();
    Client *findClient(Window win) const;
    Client *findDock(Window win) const;
    Client *findDesktop(Window win) const;
    long windowProperty(Window win, Atom prop, Atom type) const;
    bool hasWindowType(Window win, Atom type) const;
    bool isDockWindow(Window win) const;
    bool isDesktopWindow(Window win) const;
    bool shouldFloat(Client *c) const;
    Client *workspaceFocus(int index) const;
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
    void toggleFloating(Client *c, bool place = true);
    void toggleFullscreen(Client *c);
    void toggleMonocle();
    void cycleWindowState();
    void cycleFocus();
    void closeClient(Client *c);
    Client *directionalNeighbour(Client *from, Direction dir) const;
    void focusDirection(Direction dir);
    void swapDirection(Direction dir);
    void moveWindow(Direction dir);
    void manualMove(Direction dir);
    void handleKey(const XKeyEvent &ev);
    void handleButtonPress(const XButtonEvent &ev);
    void handleMotionNotify(const XMotionEvent &ev);
    void handleButtonRelease(const XButtonEvent &ev);

    void setupAtoms();
    void setupCheckWindow();
    void setupRootProperties();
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

    Window barWin_[8] = {};
    XftDraw *barDraw_[8] = {};
    XftFont *barFont_ = nullptr;
    XFontStruct *barCoreFont_ = nullptr;
    XftColor barFgX_ = {};
    XftColor barSelFgX_ = {};
    bool barXft_ = false;
    GC barGC_ = nullptr;
    unsigned long barBg_ = 0;
    unsigned long barFg_ = 0;
    unsigned long barSelBg_ = 0;
    unsigned long barSelFg_ = 0;
    unsigned long barLine_ = 0;
    bool barOn_ = false;
    bool barTop_ = true;
    int barH_ = 0;
    bool barVisible_ = true;
    char barStatus_[256] = {};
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
    void purgeIdlePages();
};

#include "config.hpp"

}

namespace mwm {
namespace internal {

inline int xErrorHandler(Display *, XErrorEvent *event) {
    std::fprintf(stderr, "mwm: X error %d (resource 0x%lx)\n",
                 static_cast<int>(event->error_code),
                 static_cast<unsigned long>(event->resourceid));
    return 0;
}

inline void spawnShellCommand(const char *cmd) {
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

inline unsigned long parseColor(const char *text) {
    if (!text)
        return 0;
    const char *s = text;
    if (s[0] == '#')
        ++s;
    unsigned long v = std::strtoul(s, nullptr, 16);
    if (text[0] == '#' && std::strlen(text) == 4) {
        unsigned long r = (v >> 8) & 0xf;
        unsigned long g = (v >> 4) & 0xf;
        unsigned long b = v & 0xf;
        return (r * 17 << 16) | (g * 17 << 8) | (b * 17);
    }
    return v;
}

inline unsigned long allocColorPixelRgb(Display *dpy, Colormap cmap,
                                        unsigned long rgb) {
    XColor color{};
    color.red = static_cast<unsigned short>(((rgb >> 16) & 0xff) * 257);
    color.green = static_cast<unsigned short>(((rgb >> 8) & 0xff) * 257);
    color.blue = static_cast<unsigned short>((rgb & 0xff) * 257);
    if (XAllocColor(dpy, cmap, &color) != 0)
        return color.pixel;
    return rgb;
}

inline unsigned long allocColorPixel(Display *dpy, Colormap cmap,
                                     const char *text) {
    return allocColorPixelRgb(dpy, cmap, parseColor(text));
}

template <typename Vec>
inline Client *findByWindow(const Vec &v, Window win) {
    for (Client *c : v)
        if (c->win == win)
            return c;
    return nullptr;
}

}
}

namespace mwm {
using namespace internal;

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

WM::WM() : workspaces_(static_cast<size_t>(nworkspaces)) {
#ifdef __GLIBC__
    mallopt(M_ARENA_MAX, 1);
    mallopt(M_TRIM_THRESHOLD, 64 * 1024);
#endif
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
    monitors_[0].work = {0, 0, screenW_, screenH_};
    Colormap cmap = DefaultColormap(dpy_, screen_);
    focusedBorderPixel_ = allocColorPixel(dpy_, cmap, col_focus);
    unfocusedBorderPixel_ =
        allocColorPixel(dpy_, cmap, col_unfocus);
}

WM::~WM() {
    if (!dpy_)
        return;

    XDeleteProperty(dpy_, root_, aNetSupportingWmCheck);
    XDeleteProperty(dpy_, root_, aNetSupported);
    XDeleteProperty(dpy_, root_, aNetClientList);
    XDeleteProperty(dpy_, root_, aNetClientListStacking);
    XDeleteProperty(dpy_, root_, aNetActiveWindow);
    XDeleteProperty(dpy_, root_, aNetWorkarea);
    XDeleteProperty(dpy_, root_, aNetCurrentDesktop);
    XDeleteProperty(dpy_, root_, aNetNumberOfDesktops);
    XDeleteProperty(dpy_, root_, aNetDesktopNames);
    if (defaultCursor_ != None)
        XUndefineCursor(dpy_, root_);
    if (checkWin_ != None)
        XDestroyWindow(dpy_, checkWin_);
    XSetInputFocus(dpy_, root_, RevertToPointerRoot, CurrentTime);
    XUngrabKey(dpy_, AnyKey, AnyModifier, root_);
    XUngrabButton(dpy_, AnyButton, AnyModifier, root_);
    destroyBar();
    for (Client *c : clients_)
        delete c;
    for (Client *c : docks_)
        delete c;
    for (Client *c : desktops_)
        delete c;
    if (defaultCursor_ != None)
        XFreeCursor(dpy_, defaultCursor_);
    if (moveCursor_ != None)
        XFreeCursor(dpy_, moveCursor_);
    if (resizeCursor_ != None)
        XFreeCursor(dpy_, resizeCursor_);
    XCloseDisplay(dpy_);
    dpy_ = nullptr;
}

void WM::setupRootCursor() {
    defaultCursor_ = XCreateFontCursor(dpy_, XC_left_ptr);
    moveCursor_ = XCreateFontCursor(dpy_, XC_fleur);
    resizeCursor_ = XCreateFontCursor(dpy_, XC_bottom_right_corner);
    if (defaultCursor_ != None)
        XDefineCursor(dpy_, root_, defaultCursor_);
    XClearWindow(dpy_, root_);
    XFlush(dpy_);
}

bool WM::adoptRootPixmap() {
    Pixmap ext = rootPixmapId(aXRootPMapId);
    if (ext == None)
        return false;
    Window r;
    int x, y;
    unsigned int w, h, bw, depth;
    if (!XGetGeometry(dpy_, ext, &r, &x, &y, &w, &h, &bw, &depth) || w == 0 ||
        h == 0)
        return false;
    XSetWindowBackgroundPixmap(dpy_, root_, ext);
    adoptedRootPixmap_ = ext;
    XClearWindow(dpy_, root_);
    XSync(dpy_, False);
    lastBgPixel_ = sampleRootPixel();
    return true;
}

Pixmap WM::rootPixmapId(Atom prop) const {
    Atom at;
    int fmt = 0;
    unsigned long nitems = 0, after = 0;
    unsigned char *data = nullptr;
    Pixmap id = None;
    if (XGetWindowProperty(dpy_, root_, prop, 0, 1, False, XA_PIXMAP,
                           &at, &fmt, &nitems, &after, &data) == Success &&
        data && nitems >= 1)
        id = static_cast<Pixmap>(reinterpret_cast<long *>(data)[0]);
    if (data)
        XFree(data);
    return id;
}

void WM::publishRootPixmap(unsigned long pixel) {
    Pixmap old = ownRootPixmap_;
    Pixmap pm = XCreatePixmap(dpy_, root_, static_cast<unsigned int>(screenW_),
                              static_cast<unsigned int>(screenH_),
                              DefaultDepth(dpy_, screen_));
    GC gc = XCreateGC(dpy_, pm, 0, nullptr);
    XSetForeground(dpy_, gc, pixel);
    XFillRectangle(dpy_, pm, gc, 0, 0, static_cast<unsigned int>(screenW_),
                   static_cast<unsigned int>(screenH_));
    XFreeGC(dpy_, gc);
    XSetWindowBackgroundPixmap(dpy_, root_, pm);
    XChangeProperty(dpy_, root_, aXRootPMapId, XA_PIXMAP, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&pm), 1);
    XChangeProperty(dpy_, root_, aESetRootPMapId, XA_PIXMAP, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&pm), 1);
    ownRootPixmap_ = pm;
    adoptedRootPixmap_ = None;
    lastBgPixel_ = pixel;
    if (old != None && old != pm)
        XFreePixmap(dpy_, old);
    XClearWindow(dpy_, root_);
}

unsigned long WM::sampleRootPixel() {
    int pts[4][2] = {{0, 0},
                     {screenW_ - 1, 0},
                     {0, screenH_ - 1},
                     {screenW_ - 1, screenH_ - 1}};
    for (auto &pt : pts) {
        int x = pt[0], y = pt[1];
        bool covered = false;
        if (barOn_ && barVisible_) {
            for (int m = 0; m < nmon_; ++m) {
                if (barWin_[m] == None)
                    continue;
                Rect br = barRect(m);
                if (x >= br.x && x < br.x + br.w && y >= br.y && y < br.y + br.h)
                    covered = true;
            }
        }
        if (!covered) {
            for (Client *c : clients_) {
                if (c->mapped && visibleOn(c, c->monitor) && x >= c->x &&
                    x < c->x + c->w && y >= c->y && y < c->y + c->h) {
                    covered = true;
                    break;
                }
            }
        }
        if (covered)
            continue;
        XImage *img = XGetImage(dpy_, root_, x, y, 1, 1, AllPlanes, ZPixmap);
        if (img) {
            unsigned long px = XGetPixel(img, 0, 0);
            XDestroyImage(img);
            return px;
        }
        return lastBgPixel_;
    }
    return lastBgPixel_;
}

void WM::ensureRootPixmap() {
    if (col_bg[0] == '\0' && ownRootPixmap_ == None)
        return;
    Pixmap id = rootPixmapId(aXRootPMapId);
    bool missing = id == None;
    if (id != None && id != ownRootPixmap_) {
        if (id == adoptedRootPixmap_) {
            Window r;
            int x, y;
            unsigned int w, h, bw, depth;
            if (XGetGeometry(dpy_, id, &r, &x, &y, &w, &h, &bw, &depth) && w > 0)
                return;
            adoptedRootPixmap_ = None;
            missing = true;
        } else if (adoptRootPixmap()) {
            if (ownRootPixmap_ != None) {
                XFreePixmap(dpy_, ownRootPixmap_);
                ownRootPixmap_ = None;
            }
            return;
        }
        missing = true;
    }
    unsigned long pixel = sampleRootPixel();
    if (pixel == 0 && id == ownRootPixmap_ && ownRootPixmap_ != None) {
        XSetWindowBackgroundPixmap(dpy_, root_, ownRootPixmap_);
        XClearWindow(dpy_, root_);
        XSync(dpy_, False);
        pixel = sampleRootPixel();
        if (pixel == 0)
            return;
    }
    if (pixel == 0 && missing && lastBgPixel_ != 0) {
        XClearWindow(dpy_, root_);
        XSync(dpy_, False);
        pixel = sampleRootPixel();
        if (pixel == 0)
            pixel = lastBgPixel_;
    }
    if (id == ownRootPixmap_ && pixel == lastBgPixel_ &&
        rootPixmapId(aESetRootPMapId) == ownRootPixmap_)
        return;
    publishRootPixmap(pixel);
}

void WM::setupRootBackground() {
    if (adoptRootPixmap()) {
        XClearWindow(dpy_, root_);
        XFlush(dpy_);
        return;
    }
    if (col_bg[0] == '\0')
        return;
    XSetWindowBackgroundPixmap(dpy_, root_, None);
    XClearWindow(dpy_, root_);
    XSync(dpy_, False);
    unsigned long px = 0;
    XImage *img = XGetImage(dpy_, root_, 0, 0, 1, 1, AllPlanes, ZPixmap);
    if (img) {
        px = XGetPixel(img, 0, 0);
        XDestroyImage(img);
    }
    unsigned long pixel = 0;
    if (px != 0) {
        pixel = px;
    } else if (col_bg[0] != '\0') {
        pixel = allocColorPixel(dpy_, DefaultColormap(dpy_, screen_), col_bg);
    } else {
        return;
    }
    XSetWindowBackground(dpy_, root_, pixel);
    publishRootPixmap(pixel);
    XClearWindow(dpy_, root_);
    XFlush(dpy_);
}

void WM::setupMonitors() {
    int err = 0;
    if (XRRQueryExtension(dpy_, &rrEventBase_, &err)) {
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
    if (rrEventBase_ >= 0) {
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
                        if (next[j].crtc == static_cast<unsigned long>(out->crtc))
                            dup = true;
                    if (!dup) {
                        XRRCrtcInfo *info =
                            XRRGetCrtcInfo(dpy_, res, out->crtc);
                        if (info) {
                            if (info->width > 0 && info->height > 0) {
                                next[n].geom = {info->x, info->y,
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
    for (int i = 0; i < n; ++i) {
        if (i < oldn) {
            next[i].selws = old[i].selws;
            next[i].focused = old[i].focused;
        }
    }
    bool used[64] = {};
    for (int i = 0; i < n; ++i) {
        int ws = next[i].selws;
        if (ws < 0 || ws >= nworkspaces || ws >= 64 || used[ws]) {
            ws = 0;
            while (ws < nworkspaces && ws < 64 && used[ws])
                ++ws;
            if (ws >= nworkspaces || ws >= 64)
                ws = 0;
            next[i].selws = ws;
        }
        if (next[i].selws >= 0 && next[i].selws < 64)
            used[next[i].selws] = true;
    }
    if (selmon_ >= n)
        selmon_ = 0;
    for (int i = 0; i < n; ++i)
        monitors_[i] = next[i];
    nmon_ = n;
    for (Client *c : clients_) {
        int found = -1;
        for (int m = 0; m < nmon_; ++m)
            if (monitors_[m].selws == c->workspace)
                found = m;
        c->monitor = found >= 0 ? found : selmon_;
    }
}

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

bool WM::isManaged(Client *c) const {
    return c && std::find(clients_.begin(), clients_.end(), c) !=
                    clients_.end();
}

void WM::cancelDrag() {
    if (dragMode_ == DragMode::Idle) {
        dragClient_ = nullptr;
        return;
    }
    dragMode_ = DragMode::Idle;
    dragClient_ = nullptr;
    XUngrabPointer(dpy_, CurrentTime);
    if (defaultCursor_ != None)
        XDefineCursor(dpy_, root_, defaultCursor_);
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

Client *WM::findClient(Window win) const {
    return findByWindow(clients_, win);
}

Client *WM::findDock(Window win) const {
    return findByWindow(docks_, win);
}

Client *WM::findDesktop(Window win) const {
    return findByWindow(desktops_, win);
}

long WM::windowProperty(Window win, Atom prop, Atom type) const {
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = nullptr;
    long result = 0;
    if (XGetWindowProperty(dpy_, win, prop, 0, 1, False, type,
                           &actualType, &actualFormat, &nitems, &bytesAfter,
                           &data) == Success &&
        data && nitems >= 1) {
        result = reinterpret_cast<long *>(data)[0];
    }
    if (data)
        XFree(data);
    return result;
}

bool WM::hasWindowType(Window win, Atom type) const {
    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = nullptr;
    bool found = false;
    if (XGetWindowProperty(dpy_, win, aNetWmWindowType, 0, 32, False,
                           XA_ATOM, &actualType, &actualFormat, &nitems,
                           &bytesAfter, &data) == Success &&
        data) {
        auto *atoms = reinterpret_cast<Atom *>(data);
        for (unsigned long i = 0; i < nitems; ++i)
            if (atoms[i] == type)
                found = true;
    }
    if (data)
        XFree(data);
    return found;
}

bool WM::isDockWindow(Window win) const {
    return hasWindowType(win, aNetWmWindowTypeDock);
}

bool WM::isDesktopWindow(Window win) const {
    return hasWindowType(win, aNetWmWindowTypeDesktop);
}

bool WM::shouldFloat(Client *c) const {
    if (c->transientFor != None && findClient(c->transientFor))
        return true;
    if (hasWindowType(c->win, aNetWmWindowTypeDialog))
        return true;
    XSizeHints hints{};
    long supplied = 0;
    if (XGetWMNormalHints(dpy_, c->win, &hints, &supplied)) {
        const bool hasMin = (hints.flags & PMinSize) != 0;
        const bool hasMax = (hints.flags & PMaxSize) != 0;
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

void WM::mapClient(Client *c) {
    if (c->mapped)
        return;
    XMapWindow(dpy_, c->win);
    c->mapped = true;
}

void WM::hideClient(Client *c) {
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
        if (visibleOn(c, c->monitor))
            mapClient(c);
        layout();
        return;
    }
    if (findDock(win))
        return;
    if (findDesktop(win))
        return;
    if (isBarWindow(win))
        return;

    XWindowAttributes attr{};
    if (!XGetWindowAttributes(dpy_, win, &attr))
        return;
    if (attr.override_redirect)
        return;

    auto *c = new Client{};
    c->win = win;
    c->x = attr.x;
    c->y = attr.y;
    c->w = attr.width;
    c->h = attr.height;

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

    c->transientFor = static_cast<Window>(
        windowProperty(win, aWmTransientFor, XA_WINDOW));

    c->monitor = selmon_;
    c->workspace = monitors_[selmon_].selws;
    if (Client *owner = findClient(c->transientFor)) {
        c->workspace = owner->workspace;
        c->monitor = owner->monitor;
    }

    XSetWindowBorderWidth(dpy_, win,
                          static_cast<unsigned int>(borderpx));
    XSetWindowBorder(dpy_, win, unfocusedBorderPixel_);

    XSelectInput(dpy_, win, PropertyChangeMask | EnterWindowMask);
    applyButtonGrabs(c, false);

    clients_.push_back(c);

    if (shouldFloat(c)) {
        c->floating = true;
        Rect wa = computeWorkarea(monitors_[c->monitor]);
        int w = c->w > 1 ? c->w : static_cast<int>(wa.w * floatfrac);
        int h = c->h > 1 ? c->h : static_cast<int>(wa.h * floatfrac);
        w = std::min(w, wa.w);
        h = std::min(h, wa.h);
        w += 2 * borderpx;
        h += 2 * borderpx;
        c->w = w;
        c->h = h;
        c->x = wa.x + std::max(0, (wa.w - w) / 2);
        c->y = wa.y + std::max(0, (wa.h - h) / 2);
    } else {
        insertTiled(c);
    }

    {
        long v = c->workspace;
        XChangeProperty(dpy_, win, aNetWmDesktop, XA_CARDINAL, 32,
                        PropModeReplace,
                        reinterpret_cast<const unsigned char *>(&v), 1);
    }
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
    auto xit = std::find(desktops_.begin(), desktops_.end(), c);
    if (xit != desktops_.end()) {
        if (focused_ == c)
            focused_ = nullptr;
        desktops_.erase(xit);
        delete c;
        return;
    }
    auto dit = std::find(docks_.begin(), docks_.end(), c);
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

    Workspace &ws = workspaces_[static_cast<size_t>(wsIndex)];
    if (ws.focused == c)
        ws.focused = nullptr;
    if (focused_ == c)
        focused_ = nullptr;

    Client *next = nullptr;
    if (wsIndex == curWs())
        next = wasFocused ? workspaceFocus(curWs()) : focused_;
    delete c;

    updateClientList();
    layout();
    if (wsIndex == curWs()) {
        setFocus(next, true);
    } else {
        updateActiveWindow();
    }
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
        XSetWindowBorder(dpy_, old->win, unfocusedBorderPixel_);
        updateNetState(old);
        applyButtonGrabs(old, false);
    }
    if (c) {
        if (c->monitor >= 0 && c->monitor < nmon_)
            selmon_ = c->monitor;
        workspaces_[static_cast<size_t>(c->workspace)].focused = c;
        if (c->monitor >= 0 && c->monitor < nmon_)
            monitors_[c->monitor].focused = c;
        XSetWindowBorder(dpy_, c->win, focusedBorderPixel_);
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
    XSendEvent(dpy, c->win, False, StructureNotifyMask, reinterpret_cast<XEvent *>(&ce));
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
            c->w = ev.width + 2 * borderpx;
        if (ev.value_mask & CWHeight)
            c->h = ev.height + 2 * borderpx;
        configureFloating(c);
        if (ev.value_mask & CWBorderWidth)
            XSetWindowBorderWidth(dpy_, c->win,
                                  static_cast<unsigned int>(borderpx));
        if (ev.value_mask & (CWSibling | CWStackMode)) {
            XWindowChanges wc{};
            wc.sibling = ev.above;
            wc.stack_mode = ev.detail;
            XConfigureWindow(dpy_, c->win, ev.value_mask & (CWSibling | CWStackMode), &wc);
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
    XFlush(dpy_);

    running_ = true;
    while (running_) {
        if (XPending(dpy_) == 0) {
            // Idle: drop clean file-backed pages, then block with no
            // timer. Root/bar updates arrive as X events (Expose,
            // PropertyNotify), so no periodic polling is needed.
            purgeIdlePages();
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
        if (ev.type == Expose && ev.xexpose.window == root_ &&
            ev.xexpose.count == 0) {
            ensureRootPixmap();
            XFlush(dpy_);
            continue;
        }
        if (ev.type == ButtonPress && barMonitor(ev.xbutton.window) >= 0) {
            handleButtonPress(ev.xbutton);
            XFlush(dpy_);
            continue;
        }
        if (rrEventBase_ >= 0 &&
            (ev.type == rrEventBase_ + RRScreenChangeNotify ||
             ev.type == rrEventBase_ + RRNotify)) {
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
            if (!findClient(win) && !findDock(win)) {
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
            } else if (Client *c = findClient(win)) {
                if (visibleOn(c, c->monitor))
                    mapClient(c);
            } else if (findDesktop(win)) {
                XMapWindow(dpy_, win);
                XLowerWindow(dpy_, win);
            } else {
                XMapWindow(dpy_, win);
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
                unmanage(c);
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

                barDraw_[bm] = nullptr;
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

namespace mwm {

static int ceilSqrt(int n) {
    int r = 1;
    while (r * r < n)
        ++r;
    return r;
}

static int roundHalfUp(double v) { return static_cast<int>(v + 0.5); }
bool WM::isTiled(Client *c) const {
    return tiledIndex(c) >= 0;
}

int WM::tiledIndex(Client *c) const {
    if (!isManaged(c))
        return -1;
    const Workspace &ws = workspaces_[static_cast<size_t>(c->workspace)];
    for (size_t i = 0; i < ws.tiled.size(); ++i)
        if (ws.tiled[i] == c)
            return static_cast<int>(i);
    return -1;
}

void WM::insertTiled(Client *c) {
    Workspace &ws = workspaces_[static_cast<size_t>(c->workspace)];
    if (isTiled(c))
        return;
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
    int bw = c->fullscreen ? 0 : borderpx;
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
    r.w = std::clamp(r.w, 1, wa.w);
    r.h = std::clamp(r.h, 1, wa.h);
    r.x = std::clamp(r.x, wa.x, wa.x + wa.w - r.w);
    r.y = std::clamp(r.y, wa.y, wa.y + wa.h - r.h);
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
        c->w = std::clamp(c->w, minsize, wa.w);
        c->h = std::clamp(c->h, minsize, wa.h);
        c->x = std::clamp(c->x, wa.x, wa.x + wa.w - c->w);
        c->y = std::clamp(c->y, wa.y, wa.y + wa.h - c->h);
        applyRect(c, {c->x, c->y, c->w, c->h});
        XFlush(dpy_);
        return;
    }
    int idx = tiledIndex(c);
    if (idx < 0)
        return;
    Workspace &ws = workspaces_[static_cast<size_t>(c->workspace)];
    int n = static_cast<int>(ws.tiled.size());
    if (n < 2)
        return;
    auto ensure = [](std::vector<double> &v, int m) {
        if (static_cast<int>(v.size()) != m)
            v.assign(static_cast<size_t>(m), 1.0);
    };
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
        ensure(ws.colRatios, 2);
        ensure(ws.rowRatios, 2);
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
        ensure(ws.colRatios, cols);
        ensure(ws.rowRatios, rows);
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
        Rect innerArea{mon.work.x + oh, mon.work.y + ov,
                       std::max(1, mon.work.w - 2 * oh),
                       std::max(1, mon.work.h - 2 * ov)};
        auto cellRect = [ih, iv](Rect cell) {
            return Rect{cell.x + ih, cell.y + iv,
                        std::max(1, cell.w - 2 * ih),
                        std::max(1, cell.h - 2 * iv)};
        };
        auto ensureRatios = [](std::vector<double> &v, int n) {
            if (static_cast<int>(v.size()) != n)
                v.assign(static_cast<size_t>(n), 1.0);
        };
        if (ws.monocle && tiledCount > 0) {
            for (Client *tc : ws.tiled) {
                if (tc->monitor != m || tc->fullscreen)
                    continue;
                applyRect(tc, cellRect(innerArea));
            }
            if (ws.focused && ws.focused->monitor == m)
                XRaiseWindow(dpy_, ws.focused->win);
        } else if (tiledCount == 3) {
            ensureRatios(ws.colRatios, 2);
            ensureRatios(ws.rowRatios, 2);
            double cs = ws.colRatios[0] + ws.colRatios[1];
            double rs = ws.rowRatios[0] + ws.rowRatios[1];
            int masterW = std::clamp(
                static_cast<int>(roundHalfUp(innerArea.w * ws.colRatios[0] / cs)),
                10, std::max(10, innerArea.w - 10));
            int stackH = std::clamp(
                static_cast<int>(roundHalfUp(innerArea.h * ws.rowRatios[0] / rs)),
                10, std::max(10, innerArea.h - 10));
            int idx = 0;
            for (Client *tc : ws.tiled) {
                if (tc->monitor != m)
                    continue;
                if (!tc->fullscreen) {
                    if (idx == 0)
                        applyRect(tc, cellRect({innerArea.x, innerArea.y, masterW,
                                                innerArea.h}));
                    else if (idx == 1)
                        applyRect(tc, cellRect({innerArea.x + masterW, innerArea.y,
                                                innerArea.w - masterW, stackH}));
                    else
                        applyRect(tc, cellRect({innerArea.x + masterW,
                                                innerArea.y + stackH,
                                                innerArea.w - masterW,
                                                innerArea.h - stackH}));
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
                    int x0 = innerArea.x + static_cast<int>(roundHalfUp(
                                               innerArea.w * beforeX / colSum));
                    int x1 = innerArea.x +
                             static_cast<int>(roundHalfUp(
                                 innerArea.w * (beforeX + ws.colRatios[static_cast<size_t>(col)]) / colSum));
                    int y0 = innerArea.y + static_cast<int>(roundHalfUp(
                                               innerArea.h * beforeY / rowSum));
                    int y1 = innerArea.y +
                             static_cast<int>(roundHalfUp(
                                 innerArea.h * (beforeY + ws.rowRatios[static_cast<size_t>(row)]) / rowSum));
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

}

namespace mwm {
using namespace internal;

static const unsigned int grabExtras[] = {0, LockMask, Mod2Mask,
                                          LockMask | Mod2Mask};

void WM::grabKeys() {
    for (const Keybind &kb : keys) {
        KeyCode kc = XKeysymToKeycode(dpy_, kb.keysym);
        if (!kc)
            continue;
        for (unsigned int extra : grabExtras)
            XGrabKey(dpy_, kc, (kb.modifiers | extra), root_,
                     True, GrabModeAsync, GrabModeAsync);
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
    int x, y;
    if (target) {
        x = target->x + target->w / 2;
        y = target->y + target->h / 2;
    } else {
        x = monitors_[m].geom.x + monitors_[m].geom.w / 2;
        y = monitors_[m].geom.y + monitors_[m].geom.h / 2;
    }
    XWarpPointer(dpy_, None, root_, 0, 0, 0, 0, x, y);
    XFlush(dpy_);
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
    bool wasTiled = !c->floating && isTiled(c);
    removeTiled(c);
    clearStaleRefs(c);
    c->monitor = target;
    c->workspace = monitors_[target].selws;
    if (wasTiled)
        insertTiled(c);
    long v = c->workspace;
    XChangeProperty(dpy_, c->win, aNetWmDesktop, XA_CARDINAL, 32,
                    PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&v), 1);
    layout();
    focused_ = workspaceFocus(curWs());
    setFocus(focused_, true);
}

void WM::sendToWorkspace(Client *c, int index) {
    if (!c || index < 0 || index >= nworkspaces ||
        index == c->workspace)
        return;
    int oldWs = c->workspace;
    bool wasFocused = focused_ == c;
    bool wasTiled = !c->floating && isTiled(c);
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
    long v = index;
    XChangeProperty(dpy_, c->win, aNetWmDesktop, XA_CARDINAL, 32,
                    PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&v), 1);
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

void WM::toggleFloating(Client *c, bool place) {
    if (!c || c->fullscreen)
        return;
    if (c->floating) {
        c->floating = false;
        insertTiled(c);
    } else {
        Rect keep{c->x, c->y, c->w, c->h};
        Rect wa = computeWorkarea(monitors_[c->monitor]);
        if (keep.w < minsize || keep.h < minsize) {
            keep.w = static_cast<int>(wa.w * floatfrac);
            keep.h = static_cast<int>(wa.h * floatfrac);
            keep.x = wa.x + std::max(0, (wa.w - keep.w) / 2);
            keep.y = wa.y + std::max(0, (wa.h - keep.h) / 2);
        }
        if (place) {
            keep.w = static_cast<int>(wa.w * floatfrac);
            keep.h = static_cast<int>(wa.h * floatfrac);
            if (floatingPlacement == FloatingPlacement::Center) {
                keep.x = wa.x + std::max(0, (wa.w - keep.w) / 2);
                keep.y = wa.y + std::max(0, (wa.h - keep.h) / 2);
            } else if (floatingPlacement == FloatingPlacement::Cascade) {
                int idx = 0;
                for (Client *o : clients_)
                    if (o != c && o->workspace == c->workspace && o->floating)
                        ++idx;
                keep.x = wa.x + cascadeBaseX +
                         idx * cascadeStepX;
                keep.y = wa.y + cascadeBaseY +
                         idx * cascadeStepY;
                keep.w = std::min(keep.w,
                                  std::max(50, wa.w - (keep.x - wa.x)));
                keep.h = std::min(keep.h,
                                  std::max(50, wa.h - (keep.y - wa.y)));
                keep.x = std::clamp(keep.x, wa.x, wa.x + wa.w - keep.w);
                keep.y = std::clamp(keep.y, wa.y, wa.y + wa.h - keep.h);
            }
        }
        removeTiled(c);
        c->floating = true;
        c->x = keep.x;
        c->y = keep.y;
        c->w = keep.w;
        c->h = keep.h;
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

void WM::focusDirection(Direction dir) {
    if (!focused_)
        return;
    if (Client *n = directionalNeighbour(focused_, dir))
        setFocus(n, true);
}

void WM::moveWindow(Direction dir) {
    Client *c = focused_;
    if (!c || c->fullscreen)
        return;
    if (!c->floating)
        return;
    int step = movepx;
    switch (dir) {
    case Direction::Left:
        c->x -= step;
        break;
    case Direction::Right:
        c->x += step;
        break;
    case Direction::Up:
        c->y -= step;
        break;
    case Direction::Down:
        c->y += step;
        break;
    }
    Rect wa = computeWorkarea(monitors_[c->monitor]);
    c->x = std::clamp(c->x, wa.x, wa.x + wa.w - c->w);
    c->y = std::clamp(c->y, wa.y, wa.y + wa.h - c->h);
    applyRect(c, {c->x, c->y, c->w, c->h});
    XFlush(dpy_);
}

void WM::manualMove(Direction dir) {
    Client *c = focused_;
    if (!c || c->fullscreen)
        return;
    if (!c->floating)
        toggleFloating(c, false);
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

    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = nullptr;

    bool supportsDelete = false;
    if (XGetWindowProperty(dpy_, c->win, aWmProtocols, 0, 16, False,
                           XA_ATOM, &actualType, &actualFormat, &nitems,
                           &bytesAfter, &data) == Success &&
        data) {
        auto *atoms = reinterpret_cast<Atom *>(data);
        for (unsigned long i = 0; i < nitems; ++i)
            if (atoms[i] == aWmDeleteWindow)
                supportsDelete = true;
    }
    if (data)
        XFree(data);

    if (supportsDelete) {
        XEvent ev{};
        ev.xclient.type = ClientMessage;
        ev.xclient.window = c->win;
        ev.xclient.message_type = aWmProtocols;
        ev.xclient.format = 32;
        ev.xclient.data.l[0] = static_cast<long>(aWmDeleteWindow);
        ev.xclient.data.l[1] = static_cast<long>(CurrentTime);
        XSendEvent(dpy_, c->win, False, NoEventMask,
                   reinterpret_cast<XEvent *>(&ev));
    } else {
        XKillClient(dpy_, c->win);
    }
}

void WM::handleKey(const XKeyEvent &ev) {
    const unsigned int cleaned = ev.state & ~(LockMask | Mod2Mask);
    for (const Keybind &kb : keys) {
        const unsigned int bindMods = kb.modifiers & ~(LockMask | Mod2Mask);
        if (bindMods != cleaned)
            continue;
        KeyCode kc = XKeysymToKeycode(dpy_, kb.keysym);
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
        c = clientForWindow(ev.window);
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
    if (!c)
        return;

    if (ev.button == 1)
        dragMode_ = DragMode::Move;
    else if (ev.button == 3)
        dragMode_ = DragMode::Resize;

    else
        return;

    if (c->fullscreen)
        return;

    setFocus(c, true);

    bool anchorLeft = ev.x_root < c->x + c->w / 2;
    bool anchorTop = ev.y_root < c->y + c->h / 2;
    if (!c->floating)
        toggleFloating(c, false);

    dragClient_ = c;
    dragStartX_ = ev.x_root;
    dragStartY_ = ev.y_root;
    dragOrigX_ = c->x;
    dragOrigY_ = c->y;
    dragOrigW_ = c->w;
    dragOrigH_ = c->h;
    dragAnchorLeft_ = anchorLeft;
    dragAnchorTop_ = anchorTop;

    Cursor dragCursor = dragMode_ == DragMode::Move ? moveCursor_
                                                    : resizeCursor_;
    if (dragCursor == None)
        dragCursor = defaultCursor_;
    int grabRes = -1;
    for (int attempt = 0; attempt < 2 && grabRes != GrabSuccess; ++attempt) {
        if (attempt)
            XAllowEvents(dpy_, ReplayPointer, CurrentTime);
        grabRes = XGrabPointer(dpy_, root_, False,
                               PointerMotionMask | ButtonReleaseMask,
                               GrabModeAsync, GrabModeAsync, None, dragCursor,
                               CurrentTime);
    }
    if (grabRes != GrabSuccess) {
        dragMode_ = DragMode::Idle;
        dragClient_ = nullptr;
        if (defaultCursor_ != None)
            XDefineCursor(dpy_, root_, defaultCursor_);
    }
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
        c->x = dragOrigX_ + dx;
        c->y = dragOrigY_ + dy;
        c->x = std::clamp(c->x, wa.x, wa.x + wa.w - c->w);
        c->y = std::clamp(c->y, wa.y, wa.y + wa.h - c->h);
    } else {
        int newW = dragAnchorLeft_ ? dragOrigW_ - dx : dragOrigW_ + dx;
        int newH = dragAnchorTop_ ? dragOrigH_ - dy : dragOrigH_ + dy;
        newW = std::clamp(newW, 1, wa.w);
        newH = std::clamp(newH, 1, wa.h);
        int nx = dragAnchorLeft_ ? dragOrigX_ + dragOrigW_ - newW : dragOrigX_;
        int ny = dragAnchorTop_ ? dragOrigY_ + dragOrigH_ - newH : dragOrigY_;
        c->w = newW;
        c->h = newH;
        c->x = std::clamp(nx, wa.x, wa.x + wa.w - newW);
        c->y = std::clamp(ny, wa.y, wa.y + wa.h - newH);
    }
    applyRect(c, {c->x, c->y, c->w, c->h});
    XFlush(dpy_);
}

void WM::handleButtonRelease(const XButtonEvent &ev) {
    (void)ev;
    if (dragMode_ == DragMode::Idle)
        return;
    cancelDrag();
    XFlush(dpy_);
}

}

namespace mwm {

void WM::setupAtoms() {
    auto atom = [this](const char *name) {
        return XInternAtom(dpy_, name, False);
    };
    aNetSupportingWmCheck = atom("_NET_SUPPORTING_WM_CHECK");
    aNetSupported = atom("_NET_SUPPORTED");
    aNetClientList = atom("_NET_CLIENT_LIST");
    aNetClientListStacking = atom("_NET_CLIENT_LIST_STACKING");
    aNetActiveWindow = atom("_NET_ACTIVE_WINDOW");
    aNetWorkarea = atom("_NET_WORKAREA");
    aNetCurrentDesktop = atom("_NET_CURRENT_DESKTOP");
    aNetNumberOfDesktops = atom("_NET_NUMBER_OF_DESKTOPS");
    aNetDesktopNames = atom("_NET_DESKTOP_NAMES");
    aNetWmName = atom("_NET_WM_NAME");
    aNetWmDesktop = atom("_NET_WM_DESKTOP");
    aNetWmStrut = atom("_NET_WM_STRUT");
    aNetWmStrutPartial = atom("_NET_WM_STRUT_PARTIAL");
    aNetWmWindowType = atom("_NET_WM_WINDOW_TYPE");
    aNetWmWindowTypeDock = atom("_NET_WM_WINDOW_TYPE_DOCK");
    aNetWmWindowTypeDesktop = atom("_NET_WM_WINDOW_TYPE_DESKTOP");
    aXRootPMapId = atom("_XROOTPMAP_ID");
    aESetRootPMapId = atom("ESETROOT_PMAP_ID");
    aNetWmWindowTypeDialog = atom("_NET_WM_WINDOW_TYPE_DIALOG");
    aNetWmState = atom("_NET_WM_STATE");
    aNetWmStateFullscreen = atom("_NET_WM_STATE_FULLSCREEN");
    aNetWmStateFocused = atom("_NET_WM_STATE_FOCUSED");
    aNetWmStateAbove = atom("_NET_WM_STATE_ABOVE");
    aNetCloseWindow = atom("_NET_CLOSE_WINDOW");
    aUTF8String = atom("UTF8_STRING");
    aWmDeleteWindow = atom("WM_DELETE_WINDOW");
    aWmProtocols = atom("WM_PROTOCOLS");
    aWmTransientFor = XA_WM_TRANSIENT_FOR;
    aMotifWmHints = atom("_MOTIF_WM_HINTS");

    XSelectInput(dpy_, root_,
                 SubstructureRedirectMask | SubstructureNotifyMask |
                     PropertyChangeMask | ButtonPressMask | ExposureMask);
}

void WM::setupCheckWindow() {
    checkWin_ = XCreateSimpleWindow(dpy_, root_, -100, -100, 1, 1, 0, 0, 0);

    const char *name = "mwm";

    XChangeProperty(dpy_, checkWin_, aNetWmName, aUTF8String, 8,
                    PropModeReplace,
                    reinterpret_cast<const unsigned char *>(name),
                    static_cast<int>(std::strlen(name)));

    XChangeProperty(dpy_, checkWin_, XA_WM_NAME, XA_STRING, 8,
                    PropModeReplace,
                    reinterpret_cast<const unsigned char *>(name),
                    static_cast<int>(std::strlen(name)));

    XChangeProperty(dpy_, checkWin_, aNetSupportingWmCheck, XA_WINDOW, 32,
                    PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&checkWin_), 1);
    XChangeProperty(dpy_, root_, aNetSupportingWmCheck, XA_WINDOW, 32,
                    PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&checkWin_), 1);
}

void WM::setupRootProperties() {
    updateSupported();
    updateDesktopProperties();
    updateWorkarea(false);
    updateClientList();
    updateActiveWindow();
}

void WM::updateSupported() {
    const Atom supported[] = {
        aNetSupportingWmCheck, aNetSupported,   aNetClientList,
        aNetClientListStacking, aNetActiveWindow, aNetWorkarea,
        aNetCurrentDesktop,    aNetNumberOfDesktops, aNetDesktopNames,
        aNetWmName,            aNetWmDesktop,   aNetWmStrut,
        aNetWmStrutPartial,    aNetWmWindowType, aNetWmWindowTypeDock,
        aNetWmWindowTypeDesktop, aNetWmWindowTypeDialog, aNetWmState,
        aNetWmStateFullscreen,   aNetWmStateFocused,    aNetWmStateAbove,
        aNetCloseWindow,
    };
    XChangeProperty(
        dpy_, root_, aNetSupported, XA_ATOM, 32, PropModeReplace,
        reinterpret_cast<const unsigned char *>(supported),
        static_cast<int>(sizeof(supported) / sizeof(supported[0])));
}

void WM::updateDesktopProperties() {
    long n = nworkspaces;
    XChangeProperty(dpy_, root_, aNetNumberOfDesktops, XA_CARDINAL, 32,
                    PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&n), 1);
    long cur = curWs();
    XChangeProperty(dpy_, root_, aNetCurrentDesktop, XA_CARDINAL, 32,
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
    XChangeProperty(dpy_, root_, aNetDesktopNames, aUTF8String, 8,
                    PropModeReplace,
                    reinterpret_cast<const unsigned char *>(names), len);
}

void WM::updateClientList() {
    Window wins[1024];
    int n = 0;
    for (Client *c : clients_) {
        if (n >= 1024)
            break;
        wins[n++] = c->win;
    }
    const unsigned char *data =
        reinterpret_cast<const unsigned char *>(wins);
    XChangeProperty(dpy_, root_, aNetClientList, XA_WINDOW, 32,
                    PropModeReplace, data, n);
    XChangeProperty(dpy_, root_, aNetClientListStacking, XA_WINDOW, 32,
                    PropModeReplace, data, n);
}

void WM::updateActiveWindow() {
    Window active = focused_ ? focused_->win : None;
    XChangeProperty(dpy_, root_, aNetActiveWindow, XA_WINDOW, 32,
                    PropModeReplace,
                    reinterpret_cast<const unsigned char *>(&active), 1);
}

Rect WM::computeWorkarea(const Monitor &mon) const {
    long left = 0, right = 0, top = 0, bottom = 0;
    int mx0 = mon.geom.x, mx1 = mon.geom.x + mon.geom.w;
    int my0 = mon.geom.y, my1 = mon.geom.y + mon.geom.h;
    for (const Client *d : docks_) {
        if (d->strutSpan[1] >= my0 && d->strutSpan[0] < my1)
            left = std::max(left, d->strutLeft);
        if (d->strutSpan[3] >= my0 && d->strutSpan[2] < my1)
            right = std::max(right, d->strutRight);
        if (d->strutSpan[5] >= mx0 && d->strutSpan[4] < mx1)
            top = std::max(top, d->strutTop);
        if (d->strutSpan[7] >= mx0 && d->strutSpan[6] < mx1)
            bottom = std::max(bottom, d->strutBottom);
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

    long values[64];
    int n = 0;
    for (int i = 0; i < nworkspaces && n < 60; ++i) {
        values[n++] = wa.x;
        values[n++] = wa.y;
        values[n++] = wa.w;
        values[n++] = wa.h;
    }
    XChangeProperty(dpy_, root_, aNetWorkarea, XA_CARDINAL, 32,
                    PropModeReplace,
                    reinterpret_cast<const unsigned char *>(values), n);
    if (relayout)
        layout();
}

void WM::readStrut(Client *c) {
    c->strutLeft = c->strutRight = c->strutTop = c->strutBottom = 0;
    c->strutSpan[0] = 0;
    c->strutSpan[1] = screenH_;
    c->strutSpan[2] = 0;
    c->strutSpan[3] = screenH_;
    c->strutSpan[4] = 0;
    c->strutSpan[5] = screenW_;
    c->strutSpan[6] = 0;
    c->strutSpan[7] = screenW_;

    Atom actualType = None;
    int actualFormat = 0;
    unsigned long nitems = 0;
    unsigned long bytesAfter = 0;
    unsigned char *data = nullptr;

    if (XGetWindowProperty(dpy_, c->win, aNetWmStrutPartial, 0, 12, False,
                           XA_CARDINAL, &actualType, &actualFormat, &nitems,
                           &bytesAfter, &data) == Success &&
        data && nitems >= 4) {
        auto *v = reinterpret_cast<long *>(data);
        c->strutLeft = v[0];
        c->strutRight = v[1];
        c->strutTop = v[2];
        c->strutBottom = v[3];
        if (nitems >= 12) {
            for (int i = 0; i < 8; ++i)
                c->strutSpan[i] = v[4 + i];
        }
        XFree(data);
        return;
    }
    if (data)
        XFree(data);
    data = nullptr;

    if (XGetWindowProperty(dpy_, c->win, aNetWmStrut, 0, 4, False,
                           XA_CARDINAL, &actualType, &actualFormat, &nitems,
                           &bytesAfter, &data) == Success &&
        data && nitems >= 4) {
        auto *v = reinterpret_cast<long *>(data);
        c->strutLeft = v[0];
        c->strutRight = v[1];
        c->strutTop = v[2];
        c->strutBottom = v[3];
    }
    if (data)
        XFree(data);
}

void WM::updateNetState(Client *c) {
    if (!c)
        return;
    Atom states[3];
    int n = 0;
    if (c->fullscreen)
        states[n++] = aNetWmStateFullscreen;
    if (c == focused_)
        states[n++] = aNetWmStateFocused;
    if (c->floating && !c->fullscreen)
        states[n++] = aNetWmStateAbove;
    XChangeProperty(dpy_, c->win, aNetWmState, XA_ATOM, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(states), n);
}

void WM::applyFullscreenState(Client *c) {
    unsigned int bw =
        c->fullscreen ? 0u : static_cast<unsigned int>(borderpx);
    XSetWindowBorderWidth(dpy_, c->win, bw);
    long hints[5] = {2, 0, c->fullscreen ? 0 : 1, 0, 0};
    XChangeProperty(dpy_, c->win, aMotifWmHints, XA_CARDINAL, 32,
                    PropModeReplace,
                    reinterpret_cast<const unsigned char *>(hints), 5);
    updateNetState(c);
}

void WM::handleClientMessage(const XClientMessageEvent &ev) {
    if (ev.format != 32)
        return;
    long l0 = ev.data.l[0];

    auto subject = [&]() -> Client * {
        if (Client *c = findClient(ev.window))
            return c;
        return findClient(static_cast<Window>(ev.data.l[2]));
    };

    if (ev.message_type == aNetActiveWindow) {
        Client *c = subject();
        if (c) {
            if (c->workspace != curWs())
                switchWorkspace(c->workspace);
            setFocus(c, true);
        }
        return;
    }
    if (ev.message_type == aNetCurrentDesktop) {
        switchWorkspace(static_cast<int>(l0));
        return;
    }
    if (ev.message_type == aNetCloseWindow) {
        closeClient(subject());
        return;
    }
    if (ev.message_type == aNetWmDesktop) {
        Client *c = findClient(ev.window);
        if (c)
            sendToWorkspace(c, static_cast<int>(l0));
        return;
    }
    if (ev.message_type == aNetWmState) {
        Client *c = findClient(ev.window);
        if (!c)
            return;

        for (int i = 1; i <= 2; ++i) {
            if (ev.data.l[i] == static_cast<long>(aNetWmStateFullscreen)) {
                long action = l0;
                bool want = action == 2 ? !c->fullscreen : action == 1;
                if (want != c->fullscreen)
                    toggleFullscreen(c);
            }
        }
        return;
    }
}

void WM::handlePropertyNotify(const XPropertyEvent &ev) {
    if (ev.window == checkWin_)
        return;
    if (ev.window == root_) {
        if (ev.atom == aXRootPMapId || ev.atom == aESetRootPMapId) {
            Pixmap id = rootPixmapId(aXRootPMapId);
            if (id == None) {
                ensureRootPixmap();
            } else if (id != ownRootPixmap_) {
                adoptRootPixmap();
                if (ownRootPixmap_ != None) {
                    XFreePixmap(dpy_, ownRootPixmap_);
                    ownRootPixmap_ = None;
                }
                XClearWindow(dpy_, root_);
            }
        } else if (ev.atom == XA_WM_NAME || ev.atom == aNetWmName) {
            readBarStatus();
            drawBars();
        }
        return;
    }
    if (Client *x = findDesktop(ev.window)) {
        if (ev.atom == aNetWmWindowType) {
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
        if (ev.atom == aNetWmStrut || ev.atom == aNetWmStrutPartial) {
            readStrut(d);
            updateWorkarea(true);
        }
        return;
    }
    Client *c = findClient(ev.window);
    if (!c)
        return;
    if (ev.atom == aNetWmState) {
        bool has = false;
        Atom at;
        int fmt = 0;
        unsigned long nitems = 0, after = 0;
        unsigned char *data = nullptr;
        if (XGetWindowProperty(dpy_, c->win, aNetWmState, 0, 8, False,
                               XA_ATOM, &at, &fmt, &nitems, &after,
                               &data) == Success &&
            data) {
            Atom *atoms = reinterpret_cast<Atom *>(data);
            for (unsigned long i = 0; i < nitems; ++i)
                if (atoms[i] == aNetWmStateFullscreen)
                    has = true;
        }
        if (data)
            XFree(data);
        if (has != c->fullscreen)
            toggleFullscreen(c);
        return;
    }
    if (ev.atom == aWmTransientFor) {
        c->transientFor = static_cast<Window>(
            windowProperty(c->win, aWmTransientFor, XA_WINDOW));
        if (c->transientFor != None && findClient(c->transientFor) &&
            !c->floating && !c->fullscreen && isTiled(c)) {
            toggleFloating(c);
        }
        return;
    }
    if (ev.atom == aNetWmDesktop) {
        long v = windowProperty(c->win, aNetWmDesktop, XA_CARDINAL);
        if (v >= 0 && v < nworkspaces &&
            static_cast<int>(v) != c->workspace) {
            sendToWorkspace(c, static_cast<int>(v));
        }
        return;
    }
    if (ev.atom == aNetWmWindowType) {
        if (isDesktopWindow(c->win)) {
            removeTiled(c);
            clearStaleRefs(c);
            auto it = std::find(clients_.begin(), clients_.end(), c);
            if (it != clients_.end())
                clients_.erase(it);
            if (focused_ == c)
                focused_ = nullptr;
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
            removeTiled(c);
            clearStaleRefs(c);
            auto it = std::find(clients_.begin(), clients_.end(), c);
            if (it != clients_.end())
                clients_.erase(it);
            if (focused_ == c)
                focused_ = nullptr;
            c->floating = false;
            XSetWindowBorderWidth(dpy_, c->win, 0);
            readStrut(c);
            docks_.push_back(c);
            updateClientList();
            updateWorkarea(true);
            setFocus(workspaceFocus(curWs()), true);
        }
        return;
    }
}

}

namespace mwm {
using namespace internal;

// A blank barfont means "no named font": setupBar uses an Xlib core
// font there, which never initializes fontconfig/freetype in this
// process (far lower idle RSS). XftFontOpenXlfd cannot be used for
// that: libXft matches XLFDs through fontconfig internally. Any real
// pattern keeps the full Xft/fontconfig behaviour in loadFont.
static bool blankFontName(const char *name) {
    if (!name)
        return true;
    for (const char *p = name; *p; ++p)
        if (*p != ' ' && *p != '\t')
            return false;
    return true;
}

static XftFont *loadFont(Display *dpy, int screen, const char *name) {
    const char *pattern = (name && *name) ? name : "monospace:size=10";
    XftFont *f = XftFontOpenName(dpy, screen, pattern);
    if (!f)
        f = XftFontOpenName(dpy, screen, "fixed");
    if (!f)
        f = XftFontOpenName(dpy, screen, "sans:size=10");
    return f;
}

static bool loadXftColor(Display *dpy, Visual *vis, Colormap cmap,
                         const char *name, XftColor *out) {
    if (!name)
        return false;
    return XftColorAllocName(dpy, vis, cmap, name, out) != 0;
}

static int getTextProp(Display *dpy, Window win, Atom prop, char *buf,
                       int size) {
    if (size <= 1)
        return 0;
    Atom actual = None;
    int format = 0;
    unsigned long nitems = 0, after = 0;
    unsigned char *data = nullptr;
    if (XGetWindowProperty(dpy, win, prop, 0, size - 1, False, AnyPropertyType,
                           &actual, &format, &nitems, &after, &data) ==
            Success &&
        data && format == 8) {
        int n = static_cast<int>(nitems);
        if (n > size - 1)
            n = size - 1;
        std::memcpy(buf, data, static_cast<size_t>(n));
        buf[n] = '\0';
        XFree(data);
        return n;
    }
    if (data)
        XFree(data);
    return 0;
}

static int windowName(Display *dpy, Window win, Atom utf8Atom, char *buf,
                      int size) {
    int n = getTextProp(dpy, win, utf8Atom, buf, size);
    if (n > 0)
        return n;
    return getTextProp(dpy, win, XA_WM_NAME, buf, size);
}

int WM::barTextW(const char *s, int n) const {
    if (!s || n <= 0)
        return 0;
    if (barCoreFont_)
        return XTextWidth(barCoreFont_, s, n);
    if (barFont_) {
        XGlyphInfo ext{};
        XftTextExtentsUtf8(dpy_, barFont_,
                           reinterpret_cast<const FcChar8 *>(s), n, &ext);
        return ext.xOff;
    }
    return n * 8;
}

int WM::barLrpad() const {
    if (barCoreFont_)
        return barCoreFont_->ascent + barCoreFont_->descent;
    return barFont_ ? barFont_->ascent + barFont_->descent : 0;
}

int WM::barTagWidth(int i) const {
    char tag[128];
    tagLabel(i, tag, sizeof(tag));
    return barTextW(tag, static_cast<int>(std::strlen(tag))) + barLrpad();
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

int WM::barTagAt(int m, int x) const {
    (void)m;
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
    Visual *vis = DefaultVisual(dpy_, screen_);
    barBg_ = allocColorPixel(dpy_, cmap, col_bar_bg);
    barFg_ = allocColorPixel(dpy_, cmap, col_bar_fg);
    barSelBg_ = allocColorPixel(dpy_, cmap, col_bar_selbg);
    barSelFg_ = allocColorPixel(dpy_, cmap, col_bar_selfg);
    barLine_ = allocColorPixel(dpy_, cmap, col_bar_line);
    if (blankFontName(barfont))
        barCoreFont_ = XLoadQueryFont(dpy_, "fixed");
    if (!barCoreFont_) {
        barXft_ = loadXftColor(dpy_, vis, cmap, col_bar_fg, &barFgX_) &&
                  loadXftColor(dpy_, vis, cmap, col_bar_selfg, &barSelFgX_);
        barFont_ = loadFont(dpy_, screen_, barfont);
    }
    int fh = barFont_ ? barFont_->ascent + barFont_->descent
             : barCoreFont_ ? barCoreFont_->ascent + barCoreFont_->descent
                            : 14;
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
    if (barCoreFont_)
        XSetFont(dpy_, barGC_, barCoreFont_->fid);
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
        if (barDraw_[i]) {
            XftDrawDestroy(barDraw_[i]);
            barDraw_[i] = nullptr;
        }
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
        XftFontClose(dpy_, barFont_);
        barFont_ = nullptr;
    }
    if (barCoreFont_) {
        XFreeFont(dpy_, barCoreFont_);
        barCoreFont_ = nullptr;
    }
    if (barXft_) {
        XftColorFree(dpy_, DefaultVisual(dpy_, screen_),
                     DefaultColormap(dpy_, screen_), &barFgX_);
        XftColorFree(dpy_, DefaultVisual(dpy_, screen_),
                     DefaultColormap(dpy_, screen_), &barSelFgX_);
        barXft_ = false;
    }
}

static Atom strutPartialAtom(Display *dpy) {
    static Atom a = None;
    if (a == None)
        a = XInternAtom(dpy, "_NET_WM_STRUT_PARTIAL", False);
    return a;
}

void WM::updateBarStrut(int m) {
    Window win = (m >= 0 && m < 8) ? barWin_[m] : None;
    if (win == None)
        return;
    Atom a = strutPartialAtom(dpy_);
    if (!barVisible_ || !barOn_) {
        XDeleteProperty(dpy_, win, a);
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
    XChangeProperty(dpy_, win, a, XA_CARDINAL, 32, PropModeReplace,
                    reinterpret_cast<const unsigned char *>(v), 12);
}

void WM::layoutBars() {
    if (!barOn_)
        return;
    int n = std::min(nmon_, 8);
    for (int m = 0; m < n; ++m) {
        Rect br = barRect(m);
        int w = br.w, x = br.x, y = br.y;
        if (barWin_[m] == None) {
            XSetWindowAttributes attrs{};
            attrs.override_redirect = True;
            attrs.background_pixel = barBg_;
            attrs.event_mask = ExposureMask | ButtonPressMask;
            barWin_[m] = XCreateWindow(
                dpy_, root_, x, y, static_cast<unsigned int>(w),
                static_cast<unsigned int>(barH_), 0, CopyFromParent,
                InputOutput, CopyFromParent,
                CWOverrideRedirect | CWBackPixel | CWEventMask, &attrs);
            XTextProperty tp{};
            char nameBuf[] = "mwm-bar";
            tp.value = reinterpret_cast<unsigned char *>(nameBuf);
            tp.encoding = XA_STRING;
            tp.format = 8;
            tp.nitems = static_cast<int>(std::strlen(nameBuf));
            XSetWMName(dpy_, barWin_[m], &tp);
            XClassHint hint{};
            hint.res_name = nameBuf;
            hint.res_class = const_cast<char *>("MwmBar");
            XSetClassHint(dpy_, barWin_[m], &hint);
            Atom dock = XInternAtom(dpy_, "_NET_WM_WINDOW_TYPE_DOCK", False);
            Atom type = XInternAtom(dpy_, "_NET_WM_WINDOW_TYPE", False);
            XChangeProperty(dpy_, barWin_[m], type, XA_ATOM, 32,
                            PropModeReplace,
                            reinterpret_cast<const unsigned char *>(&dock), 1);
            Atom sticky = XInternAtom(dpy_, "_NET_WM_STATE_STICKY", False);
            Atom states[2] = {sticky, aNetWmStateAbove};
            XChangeProperty(dpy_, barWin_[m], aNetWmState, XA_ATOM, 32,
                            PropModeReplace,
                            reinterpret_cast<const unsigned char *>(states), 2);
            if (!barCoreFont_)
                barDraw_[m] = XftDrawCreate(dpy_, barWin_[m],
                                            DefaultVisual(dpy_, screen_),
                                            DefaultColormap(dpy_, screen_));
        }
        XMoveResizeWindow(dpy_, barWin_[m], x, y,
                          static_cast<unsigned int>(w),
                          static_cast<unsigned int>(barH_));
        if (barVisible_) {
            XMapWindow(dpy_, barWin_[m]);
            XRaiseWindow(dpy_, barWin_[m]);
        } else {
            XUnmapWindow(dpy_, barWin_[m]);
        }
        updateBarStrut(m);
    }
    for (int m = n; m < 8; ++m)
        if (barWin_[m] != None) {
            if (barDraw_[m]) {
                XftDrawDestroy(barDraw_[m]);
                barDraw_[m] = nullptr;
            }
            XDestroyWindow(dpy_, barWin_[m]);
            barWin_[m] = None;
        }
    drawBars();
    XFlush(dpy_);
}

void WM::drawBar(int m) {
    if (!barOn_ || !barVisible_ || m < 0 || m >= 8 || barWin_[m] == None ||
        !barGC_ || (!barCoreFont_ && !(barFont_ && barXft_ && barDraw_[m])))
        return;
    const Monitor &mon = monitors_[m];
    int w = barRect(m).w;
    int h = barH_;
    Window win = barWin_[m];
    int lrpad = barLrpad();
    int lineH = std::min(std::max(0, barlineheight), std::max(0, h - 1));
    int contentH = h - lineH;
    int fontAsc = barFont_ ? barFont_->ascent : barCoreFont_->ascent;
    int fontDesc = barFont_ ? barFont_->descent : barCoreFont_->descent;
    int base = (contentH + fontAsc - fontDesc) / 2;
    auto drawText = [&](int tx, const char *s, int len, bool sel) {
        if (barCoreFont_) {
            XSetForeground(dpy_, barGC_, sel ? barSelFg_ : barFg_);
            XSetBackground(dpy_, barGC_, sel ? barSelBg_ : barBg_);
            XDrawImageString(dpy_, win, barGC_, tx, base, s, len);
        } else {
            XftDrawStringUtf8(barDraw_[m], sel ? &barSelFgX_ : &barFgX_,
                              barFont_, tx, base,
                              reinterpret_cast<const FcChar8 *>(s), len);
        }
    };

    XSetForeground(dpy_, barGC_, barBg_);
    XFillRectangle(dpy_, win, barGC_, 0, 0, static_cast<unsigned int>(w),
                   static_cast<unsigned int>(h));

    Client *c = workspaceFocus(mon.selws);
    char status[512] = {};
    std::snprintf(status, sizeof(status), "%s",
                  barStatus_[0] ? barStatus_ : "mwm");
    int statusLen = static_cast<int>(std::strlen(status));
    int statusW = barTextW(status, statusLen);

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
    else if (c && c->fullscreen && sym_fullscreen[0] != '\0')
        sym = sym_fullscreen;
    else if (c && c->floating)
        sym = sym_floating;
    int symLen = static_cast<int>(std::strlen(sym));
    int symW = barTextW(sym, symLen) + 8;
    XSetForeground(dpy_, barGC_, barSelBg_);
    XFillRectangle(dpy_, win, barGC_, x, 0, static_cast<unsigned int>(symW),
                   static_cast<unsigned int>(contentH));
    drawText(x + 4, sym, symLen, true);
    x += symW;

    if (c) {
        char name[512] = {};
        int nlen = windowName(dpy_, c->win, aNetWmName, name, sizeof(name));
        int avail = w - x - statusW - lrpad;
        if (nlen > 0 && avail > 0) {
            int len = nlen;
            while (len > 0 && barTextW(name, len) > avail)
                --len;
            if (len > 0)
                drawText(x + lrpad / 2, name, len, false);
        }
    }

    if (statusLen > 0) {
        int sx = std::max(0, w - statusW - lrpad / 2);
        drawText(sx, status, statusLen, false);
    }

    if (lineH > 0) {
        XSetForeground(dpy_, barGC_, barLine_);
        XFillRectangle(dpy_, win, barGC_, 0,
                       static_cast<unsigned int>(contentH),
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
    windowName(dpy_, root_, aNetWmName, barStatus_, sizeof(barStatus_));
}

void WM::purgeIdlePages() {
#ifdef __linux__
    FILE *f = std::fopen("/proc/self/maps", "r");
    if (f) {
        char line[512];
        while (std::fgets(line, sizeof(line), f)) {
            unsigned long lo = 0, hi = 0;
            char perms[8] = {};
            if (std::sscanf(line, "%lx-%lx %7s", &lo, &hi, perms) < 3)
                continue;
            // Private executable file mappings only. Read-only data
            // mappings must not be dropped: RELRO pages hold relocated
            // pointers and MADV_DONTNEED would restore file contents.
            if (!std::strchr(line, '/') || perms[0] != 'r' || perms[1] != '-' ||
                perms[2] != 'x' || perms[3] != 'p')
                continue;
            madvise(reinterpret_cast<void *>(lo), hi - lo, MADV_DONTNEED);
        }
        std::fclose(f);
    }
#endif
#ifdef __GLIBC__
    malloc_trim(0);
#endif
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
    return {mon.geom.x,
            barTop_ ? mon.geom.y : mon.geom.y + mon.geom.h - barH_,
            mon.geom.w, barH_};
}

}

int main() {
    mwm::WM wm;
    wm.run();
    return 0;
}
