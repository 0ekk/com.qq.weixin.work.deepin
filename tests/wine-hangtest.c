// Does a program hang when threads without windows draw into the windows of other threads? Opens resizable windows with rounded corners, like
// WeCom's browser window, again and again. Prints one line per 10 windows and ends after 400 (35 s); a hang shows as missing lines.
// With the argument "strips" each window gets a layered title strip like the one of WeCom, which Wine blends with the window below again and again.
// Needs no Windows headers: clang --target=i686-windows-gnu -ffreestanding -c, then ld -m i386pe -e _start with kernel32, user32, gdi32.
// tests/hang.sh runs it in a KWin session with the settings of wine-wecom.
typedef void *H; typedef unsigned U; typedef int I;
#define F(r) __declspec(dllimport) r __stdcall
F(void) ExitProcess(U); F(void) Sleep(U); F(H) GetModuleHandleA(const char *); F(U) GetTickCount(void); F(H) GetStdHandle(U); F(I) WriteFile(H, const void *, U, U *, void *); F(H) CreateThread(void *, U, void *, void *, U, U *);
F(H) CreateWindowExA(U, const char *, const char *, U, I, I, I, I, H, H, H, void *); F(I) DestroyWindow(H); F(I) SetWindowPos(H, H, I, I, I, I, U); F(unsigned short) RegisterClassA(void *); F(I) DefWindowProcA(H, U, U, I);
F(I) PeekMessageA(void *, H, U, U, U); F(I) DispatchMessageA(void *); F(I) InvalidateRect(H, void *, I); F(H) BeginPaint(H, void *); F(I) EndPaint(H, void *); F(I) FillRect(H, void *, H); F(I) SetWindowRgn(H, H, I); F(H) GetDC(H); F(I) ReleaseDC(H, H);
F(H) CreateSolidBrush(U); F(I) DeleteObject(H); F(H) CreateRoundRectRgn(I, I, I, I, I, I);
F(char *) GetCommandLineA(void); F(I) UpdateLayeredWindow(H, H, void *, void *, H, void *, U, void *, U); F(H) CreateCompatibleDC(H); F(I) DeleteDC(H); F(H) SelectObject(H, H); F(H) CreateDIBSection(H, const void *, U, void **, H, U);
struct wc { U style; void *proc; I a, b; H inst, icon, cur, bg; const char *menu, *name; };
static H inst; static volatile H newest; static I strips;
// Makes the title strip of a window, or draws it again with a new width.
static H strip(H body, H w, I x, I y, I width)
{
    struct { U size; I w, h; unsigned short planes, bpp; U comp, img; I xp, yp; U used, imp; } b = {40, 0, -28, 1, 32};
    I pos[2], size[2], src[2]; unsigned char bf[4] = {0, 0, 0, 1}; U *px; H dc, bm, old;
    if (!strips) return 0;
    b.w = size[0] = width; size[1] = 28; pos[0] = x; pos[1] = y; src[0] = src[1] = 0; bf[2] = 255;
    if (!w) w = CreateWindowExA(0x80080, "HangStrip", "", 0x90000000, x, y, width, 28, body, 0, inst, 0);
    else SetWindowPos(w, 0, x, y, width, 28, 0x14);
    dc = CreateCompatibleDC(0); bm = CreateDIBSection(dc, &b, 0, (void **)&px, 0, 0); old = SelectObject(dc, bm);
    for (I i = 0; i < width * 28; i++) px[i] = i % width > width - 40 ? 0xffffffff : 0x01000000;
    UpdateLayeredWindow(w, 0, pos, size, dc, src, 0, bf, 2);
    SelectObject(dc, old); DeleteObject(bm); DeleteDC(dc);
    return w;
}
static I __stdcall proc(H w, U m, U a, I b)
{
    if (m == 15) { I ps[16], r[4] = {0, 0, 2000, 2000}; H dc = BeginPaint(w, ps), br = CreateSolidBrush(GetTickCount() & 0xffffff); FillRect(dc, r, br); DeleteObject(br); EndPaint(w, ps); return 0; }
    if (m == 0x83 && a) return 0;  // no native frame
    return DefWindowProcA(w, m, a, b);
}
static void pump(U ms) { U t = GetTickCount(); I m[8]; do { while (PeekMessageA(m, 0, 0, 0, 1)) DispatchMessageA(m); Sleep(1); } while (GetTickCount() - t < ms); }
static U __stdcall draw(I n)
{
    H w = CreateWindowExA(0x40000, "HangTest", "", 0x90040000, 20 + 220 * n, 20, 200, 150, 0, 0, inst, 0), s = strip(w, 0, 20 + 220 * n, 20, 200);
    for (I i = 0;; i++) { I r[4] = {0, 0, 50, 50}; InvalidateRect(w, 0, 0); pump(1); H dc = GetDC(w), br = CreateSolidBrush(i); FillRect(dc, r, br); DeleteObject(br); ReleaseDC(w, dc);
        if (i % 7 == n) { SetWindowPos(w, 0, 0, 0, 200 + i % 20, 150 + i % 10, 0x16); SetWindowRgn(w, CreateRoundRectRgn(0, 0, 201 + i % 20, 151 + i % 10, 8, 8), 1); strip(w, s, 20 + 220 * n, 20, 200 + i % 20); } }
}
// Draws into the newest window from another thread, as WeCom does.
static U __stdcall other(void *x) { for (;;) { I r[4] = {0, 0, 300, 300}; H w = newest; if (!w) { Sleep(1); continue; } H dc = GetDC(w), br = CreateSolidBrush(GetTickCount() & 0xffffff); FillRect(dc, r, br); DeleteObject(br); ReleaseDC(w, dc); } }
void start(void)
{
    char s[8] = "000\n"; U k; inst = GetModuleHandleA(0);
    struct wc c = {0, proc, 0, 0, inst, 0, 0, 0, 0, "HangTest"}; RegisterClassA(&c); c.proc = DefWindowProcA; c.name = "HangStrip"; RegisterClassA(&c);
    { char *l = GetCommandLineA(); while (*l) l++; strips = l[-1] == 's'; }
    for (I i = 0; i < 4; i++) CreateThread(0, 0, draw, (void *)i, 0, 0);
    for (I i = 0; i < 2; i++) CreateThread(0, 0, other, 0, 0, 0);
    for (I i = 1; i <= 400; i++) {
        H w = CreateWindowExA(0x40000, "HangTest", "", 0x80040000, 0, 0, 780, 200, 0, 0, inst, 0); newest = w;
        SetWindowPos(w, 0, 500, 200, 600, 720, 0x54); SetWindowRgn(w, CreateRoundRectRgn(0, 0, 601, 721, 8, 8), 1); strip(w, 0, 500, 200, 600);
        pump(60); newest = 0; DestroyWindow(w); pump(5);
        if (i % 10 == 0) { s[0] = '0' + i / 100; s[1] = '0' + i / 10 % 10; WriteFile(GetStdHandle(-11), s, 4, &k, 0); }
    }
    ExitProcess(0);
}
