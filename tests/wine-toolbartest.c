// Imitates the toolbar for screen sharing, for tests/toolbar.sh: a layered window that becomes fully transparent, grows, gets its picture back and then only
// updates a small part of it, and shrinks in the same way. Prints "grown" when the big picture has to be complete, 15 times.
// Needs no Windows headers: clang --target=i686-windows-gnu -ffreestanding -c, then ld -m i386pe -e _start with kernel32, user32, gdi32.
typedef void *H; typedef unsigned U; typedef int I;
#define F(r) __declspec(dllimport) r __stdcall
F(void) ExitProcess(U); F(void) Sleep(U); F(U) GetTickCount(void); F(H) GetStdHandle(U); F(I) WriteFile(H, const void *, U, U *, void *);
F(H) CreateWindowExA(U, const char *, const char *, U, I, I, I, I, H, H, H, void *); F(unsigned short) RegisterClassA(const void *); F(I) DefWindowProcA(H, U, U, I); F(I) SetWindowPos(H, H, I, I, I, I, U); F(I) ShowWindow(H, I);
F(I) UpdateLayeredWindowIndirect(H, const void *); F(I) PeekMessageA(void *, H, U, U, U); F(I) DispatchMessageA(const void *); F(H) CreateCompatibleDC(H); F(H) SelectObject(H, H); F(H) CreateDIBSection(H, const void *, U, void **, H, U);
struct rect { I left, top, right, bottom; };
static H window, dc; static U *bits;
static void pump(U ms) { I m[8]; U t = GetTickCount(); while (GetTickCount() - t < ms) { while (PeekMessageA(m, 0, 0, 0, 1)) DispatchMessageA(m); Sleep(5); } }
static void push(I x, I width, I height, struct rect dirty, U colour)
{
    I pos[2], size[2], src[2]; U blend = 0x01ff0000;
    struct { U size; H dst; void *pos, *extent; H src; void *origin; U key; void *blend; U flags; void *dirty; } u;
    pos[0] = x; pos[1] = 300; size[0] = width; size[1] = height; src[0] = src[1] = 0;
    for (I j = dirty.top; j < dirty.bottom; j++) for (I i = dirty.left; i < dirty.right; i++) bits[j * 800 + i] = i < 5 || j < 5 || i >= width - 5 || j >= height - 5 ? 0 : colour;
    u.size = sizeof u; u.dst = 0; u.pos = pos; u.extent = size; u.src = dc; u.origin = src; u.key = 0; u.blend = &blend; u.flags = 2; u.dirty = &dirty;
    UpdateLayeredWindowIndirect(window, &u);
}
void start(void)
{
    static const struct { U style; void *proc; I a, b; H inst, icon, cur, bg; const char *menu, *name; } class = {0, DefWindowProcA, 0, 0, 0, 0, 0, 0, 0, "ToolbarTest"};
    static const struct { U size; I w, h; unsigned short planes, bpp; U comp, img; I xp, yp; U used, imp; } info = {40, 800, -120, 1, 32};
    static const struct rect small = {0, 0, 154, 49}, big = {0, 0, 796, 114}, part = {300, 40, 340, 60};
    U n;
    RegisterClassA(&class);
    dc = CreateCompatibleDC(0); SelectObject(dc, CreateDIBSection(dc, &info, 0, (void **)&bits, 0, 0));
    window = CreateWindowExA(0x08080088, "ToolbarTest", "toolbar", 0x80000000, 400, 300, 154, 49, 0, 0, 0, 0);
    ShowWindow(window, 4); push(400, 154, 49, small, 0xffff00ff); pump(800);
    for (I k = 0; k < 15; k++) {
        push(400, 154, 49, small, 0); SetWindowPos(window, 0, 100, 300, 796, 114, 0x14); push(100, 796, 114, big, 0xffff00ff);
        WriteFile(GetStdHandle(-11), "grown\n", 6, &n, 0);
        for (I q = 0; q < 5; q++) { pump(200); push(100, 796, 114, part, 0xffff00ff); }
        push(100, 796, 114, big, 0); SetWindowPos(window, 0, 400, 300, 154, 49, 0x14); push(400, 154, 49, small, 0xffff00ff); pump(700);
    }
    ExitProcess(0);
}
