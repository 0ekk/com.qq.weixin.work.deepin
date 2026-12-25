// For caption.sh. A main window with a 28 pixels high layered strip on top, like WeCom's window with its tabs. What is drawn
// below the strip has to show through it, also after a window of another process was put into the main window, which makes Wine draw
// without a buffer. Then the window grows and loses its round corners, as when it is maximized, and gets them back. Prints "PHASE COLOUR WIDTH CORNERS".
// Needs no Windows headers: clang --target=i686-windows-gnu -ffreestanding -c, then ld -m i386pe -e _start with kernel32, user32, gdi32.
// Run with WINE_X11_OWNED_FRAME=1 WINE_X11_FRAME_ATTACHED_CLASSES=CaptionStrip WINE_X11_FRAME_CAPTION_CLASSES=CaptionStrip.
typedef void *H; typedef unsigned U; typedef int I;
#define F(r) __declspec(dllimport) r __stdcall
F(char *) GetCommandLineA(void); F(void) ExitProcess(U); F(void) Sleep(U); F(H) GetModuleHandleA(const char *); F(U) GetTickCount(void); F(H) GetStdHandle(U); F(I) WriteFile(H, const void *, U, U *, void *);
F(I) CreateProcessA(const char *, char *, void *, void *, I, U, void *, const char *, void *, void *); F(I) TerminateProcess(H, U); F(U) GetModuleFileNameA(H, char *, U);
F(H) CreateWindowExA(U, const char *, const char *, U, I, I, I, I, H, H, H, void *); F(I) SetWindowPos(H, H, I, I, I, I, U); F(unsigned short) RegisterClassA(void *); F(I) DefWindowProcA(H, U, U, I); F(I) ShowWindow(H, I);
F(I) UpdateLayeredWindow(H, H, void *, void *, H, void *, U, void *, U); F(I) PeekMessageA(void *, H, U, U, U); F(I) DispatchMessageA(void *); F(I) InvalidateRect(H, void *, I); F(H) BeginPaint(H, void *); F(I) EndPaint(H, void *); F(I) FillRect(H, void *, H); F(H) FindWindowExA(H, H, const char *, const char *); F(I) PostMessageA(H, U, U, I);
F(H) CreateCompatibleDC(H); F(H) SelectObject(H, H); F(H) CreateDIBSection(H, const void *, U, void **, H, U); F(H) CreateSolidBrush(U); F(I) DeleteObject(H); F(H) CreateRoundRectRgn(I, I, I, I, I, I); F(I) SetWindowRgn(H, H, I);
struct wc { U style; void *proc; I a, b; H inst, icon, cur, bg; const char *menu, *name; };
struct bih { U size; I w, h; unsigned short planes, bpp; U comp, img; I xp, yp; U used, imp; };
static U colour = 0x0000ff;  // BGR: red
static I __stdcall proc(H w, U m, U a, I b)
{
    if (m == 15) { I ps[16], r[4] = {0, 0, 2000, 2000}; H dc = BeginPaint(w, ps), br = CreateSolidBrush(colour); FillRect(dc, r, br); DeleteObject(br); EndPaint(w, ps); return 0; }
    if (m == 0x400) colour = a;
    return DefWindowProcA(w, m, a, b);
}
static void pump(U ms) { U t = GetTickCount(); I m[8]; do { while (PeekMessageA(m, 0, 0, 0, 1)) DispatchMessageA(m); Sleep(2); } while (GetTickCount() - t < ms); }
static void say(const char *s) { U n = 0, k; while (s[n]) n++; WriteFile(GetStdHandle(-11), s, n, &k, 0); pump(1500); }
static void draw_strip(H strip, I width)
{
    struct bih b = {40, width, -28, 1, 32}; U *px; H dc = CreateCompatibleDC(0), bm = CreateDIBSection(dc, &b, 0, (void **)&px, 0, 0);
    I i, pos[2] = {200, 200}, size[2] = {width, 28}, src[2]; unsigned char bf[4] = {0, 0, 255, 1};
    src[0] = src[1] = 0;
    for (i = 0; i < width * 28; i++) px[i] = i % width > width - 40 ? 0xffffffff : 0x01000000;  // buttons on the right, the rest nearly transparent
    SelectObject(dc, bm); UpdateLayeredWindow(strip, 0, pos, size, dc, src, 0, bf, 2);
}
void start(void)
{
    char *c = GetCommandLineA(), exe[260], cmd[300]; H inst = GetModuleHandleA(0); U parent = 0, i, n;
    struct wc k = {0, proc, 0, 0, inst, 0, 0, 0, 0, "CaptionBody"}, s = {0, DefWindowProcA, 0, 0, inst, 0, 0, 0, 0, "CaptionStrip"}, o = {0, proc, 0, 0, inst, 0, 0, 0, 0, "CaptionOther"};
    RegisterClassA(&k); RegisterClassA(&s); RegisterClassA(&o);
    while (*c) c++;
    for (i = 0; c[-1] != ' ' && c[-1] != '"' && i < 32; i += 4, c--) parent |= (U)(c[-1] <= '9' ? c[-1] - '0' : c[-1] - 'a' + 10) << i;
    if (c[-1] == ' ' && i == 32) { colour = 0xff0000; H w = CreateWindowExA(0, "CaptionOther", "", 0x50000000, 0, 100, 600, 100, (H)parent, 0, inst, 0);
        for (i = 0; i < 200; i++) { InvalidateRect(w, 0, 0); pump(100); } ExitProcess(0); }  // the other process draws blue again and again, like a web page
    // Like WeCom's dialogs: owned, created with another size, rounded corners. With WINE_X11_FIXED_TRANSIENT_ARGB=1 Wine replaces its X window.
    H owner = CreateWindowExA(0, "CaptionBody", "", 0x90000000, 900, 200, 100, 100, 0, 0, inst, 0), body = CreateWindowExA(0, "CaptionBody", "body", 0x82080000, 200, 200, 640, 480, owner, 0, inst, 0);
    SetWindowRgn(body, CreateRoundRectRgn(0, 0, 641, 481, 8, 8), 1); SetWindowPos(body, 0, 200, 200, 600, 400, 0x44); SetWindowRgn(body, CreateRoundRectRgn(0, 0, 601, 401, 8, 8), 1);
    H child = CreateWindowExA(0, "CaptionBody", "", 0x50000000, 0, 0, 600, 60, body, 0, inst, 0);
    pump(300);
    H strip = CreateWindowExA(0x80080, "CaptionStrip", "", 0x90000000, 200, 200, 600, 28, body, 0, inst, 0);
    draw_strip(strip, 600);
    say("buffered red 600 round\n");
    colour = 0x00ff00; InvalidateRect(child, 0, 0); say("buffered green 600 round\n");
    n = GetModuleFileNameA(0, exe, 260); cmd[0] = '"'; for (i = 0; i < n; i++) cmd[i + 1] = exe[i]; cmd[n + 1] = '"'; cmd[n + 2] = ' ';
    for (i = 0; i < 8; i++) cmd[n + 3 + i] = "0123456789abcdef"[(U)body >> (28 - 4 * i) & 15];
    cmd[n + 11] = 0;
    static U si[17] = {68}; H pi[4]; CreateProcessA(0, cmd, 0, 0, 0, 0, 0, 0, si, pi); pump(2500);
    SetWindowPos(body, 0, 0, 0, 0, 0, 0x37); pump(300);  // a new frame makes Wine look for windows of other processes
    colour = 0x0000ff; InvalidateRect(child, 0, 0); say("direct red 600 round\n");
    colour = 0x00ff00; InvalidateRect(child, 0, 0); say("direct green 600 round\n");
    H other = FindWindowExA(body, 0, "CaptionOther", 0); SetWindowPos(other, 0, 0, 0, 600, 100, 0); say("other-process blue 600 round\n");
    PostMessageA(other, 0x400, 0x0000ff, 0); say("other-process red 600 round\n");
    for (i = 0; i < 100; i++) { InvalidateRect(body, 0, 0); pump(10); } say("steady red 600 round\n");  // drawing the same again must not redraw the strip
    SetWindowRgn(body, 0, 1); SetWindowPos(body, 0, 200, 200, 800, 500, 0x14); SetWindowPos(child, 0, 0, 0, 800, 60, 0x14); SetWindowPos(other, 0, 0, 0, 800, 100, 0x14); SetWindowPos(strip, 0, 200, 200, 800, 28, 0x14); draw_strip(strip, 800); say("maximized red 800 square\n");
    PostMessageA(other, 0x400, 0x00ff00, 0); say("maximized green 800 square\n");
    SetWindowRgn(body, CreateRoundRectRgn(0, 0, 601, 401, 8, 8), 1); SetWindowPos(body, 0, 200, 200, 600, 400, 0x14); SetWindowPos(strip, 0, 200, 200, 600, 28, 0x14); draw_strip(strip, 600); say("restored green 600 round\n");
    ShowWindow(child, 0); TerminateProcess(pi[0], 0); ExitProcess(0);
}
