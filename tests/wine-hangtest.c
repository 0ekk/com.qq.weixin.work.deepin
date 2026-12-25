// Does a program hang when threads without windows draw into the windows of other threads? Opens resizable windows with rounded corners, like
// WeCom's browser window, again and again. Prints one line per 10 windows and ends after 400 (35 s); a hang shows as missing lines.
// Needs no Windows headers: clang --target=i686-windows-gnu -ffreestanding -c, then ld -m i386pe -e _start with kernel32, user32, gdi32.
// Run it in a KWin session with the settings of wine-wecom (WINE_X11_OWNED_FRAME=1).
typedef void *H; typedef unsigned U; typedef int I;
#define F(r) __declspec(dllimport) r __stdcall
F(void) ExitProcess(U); F(void) Sleep(U); F(H) GetModuleHandleA(const char *); F(U) GetTickCount(void); F(H) GetStdHandle(U); F(I) WriteFile(H, const void *, U, U *, void *); F(H) CreateThread(void *, U, void *, void *, U, U *);
F(H) CreateWindowExA(U, const char *, const char *, U, I, I, I, I, H, H, H, void *); F(I) DestroyWindow(H); F(I) SetWindowPos(H, H, I, I, I, I, U); F(unsigned short) RegisterClassA(void *); F(I) DefWindowProcA(H, U, U, I);
F(I) PeekMessageA(void *, H, U, U, U); F(I) DispatchMessageA(void *); F(I) InvalidateRect(H, void *, I); F(H) BeginPaint(H, void *); F(I) EndPaint(H, void *); F(I) FillRect(H, void *, H); F(I) SetWindowRgn(H, H, I); F(H) GetDC(H); F(I) ReleaseDC(H, H);
F(H) CreateSolidBrush(U); F(I) DeleteObject(H); F(H) CreateRoundRectRgn(I, I, I, I, I, I);
struct wc { U style; void *proc; I a, b; H inst, icon, cur, bg; const char *menu, *name; };
static H inst; static volatile H newest;
static I __stdcall proc(H w, U m, U a, I b)
{
    if (m == 15) { I ps[16], r[4] = {0, 0, 2000, 2000}; H dc = BeginPaint(w, ps), br = CreateSolidBrush(GetTickCount() & 0xffffff); FillRect(dc, r, br); DeleteObject(br); EndPaint(w, ps); return 0; }
    if (m == 0x83 && a) return 0;  // no native frame
    return DefWindowProcA(w, m, a, b);
}
static void pump(U ms) { U t = GetTickCount(); I m[8]; do { while (PeekMessageA(m, 0, 0, 0, 1)) DispatchMessageA(m); Sleep(1); } while (GetTickCount() - t < ms); }
static U __stdcall draw(I n)
{
    H w = CreateWindowExA(0x40000, "HangTest", "", 0x90040000, 20 + 220 * n, 20, 200, 150, 0, 0, inst, 0);
    for (I i = 0;; i++) { I r[4] = {0, 0, 50, 50}; InvalidateRect(w, 0, 0); pump(1); H dc = GetDC(w), br = CreateSolidBrush(i); FillRect(dc, r, br); DeleteObject(br); ReleaseDC(w, dc);
        if (i % 7 == n) { SetWindowPos(w, 0, 0, 0, 200 + i % 20, 150 + i % 10, 0x16); SetWindowRgn(w, CreateRoundRectRgn(0, 0, 201 + i % 20, 151 + i % 10, 8, 8), 1); } }
}
// Draws into the newest window from another thread, as WeCom does.
static U __stdcall other(void *x) { for (;;) { I r[4] = {0, 0, 300, 300}; H w = newest; if (!w) { Sleep(1); continue; } H dc = GetDC(w), br = CreateSolidBrush(GetTickCount() & 0xffffff); FillRect(dc, r, br); DeleteObject(br); ReleaseDC(w, dc); } }
void start(void)
{
    char s[8] = "000\n"; U k; inst = GetModuleHandleA(0);
    struct wc c = {0, proc, 0, 0, inst, 0, 0, 0, 0, "HangTest"}; RegisterClassA(&c);
    for (I i = 0; i < 4; i++) CreateThread(0, 0, draw, (void *)i, 0, 0);
    for (I i = 0; i < 2; i++) CreateThread(0, 0, other, 0, 0, 0);
    for (I i = 1; i <= 400; i++) {
        H w = CreateWindowExA(0x40000, "HangTest", "", 0x80040000, 0, 0, 780, 200, 0, 0, inst, 0); newest = w;
        SetWindowPos(w, 0, 500, 200, 600, 720, 0x54); SetWindowRgn(w, CreateRoundRectRgn(0, 0, 601, 721, 8, 8), 1);
        pump(60); newest = 0; DestroyWindow(w); pump(5);
        if (i % 10 == 0) { s[0] = '0' + i / 100; s[1] = '0' + i / 10 % 10; WriteFile(GetStdHandle(-11), s, 4, &k, 0); }
    }
    ExitProcess(0);
}
