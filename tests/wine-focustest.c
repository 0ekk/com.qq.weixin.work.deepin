// Windows for focus.sh. "helper" imitates the MonitorWidget of WeCom's mail program: Qt makes a transparent topmost tool window of one pixel and
// shows it without activation. "back" and "front" are ordinary windows; the front one closes after 6 seconds.
typedef void *H; typedef unsigned U; typedef int I;
#define F(r) __declspec(dllimport) r __stdcall
F(char *) GetCommandLineA(void); F(void) ExitProcess(U); F(H) GetModuleHandleA(const char *); F(unsigned short) RegisterClassA(void *); F(I) DefWindowProcA(H, U, U, I); F(I) ShowWindow(H, I);
F(H) CreateWindowExA(U, const char *, const char *, U, I, I, I, I, H, H, H, void *); F(I) SetLayeredWindowAttributes(H, U, U, U); F(I) GetMessageA(void *, H, U, U); F(I) DispatchMessageA(void *); F(U) SetTimer(H, U, U, void *);
static I __stdcall proc(H w, U m, U a, I b) { if (m == 0x113) ExitProcess(0); return DefWindowProcA(w, m, a, b); }
void start(void)
{
    struct { U style; void *proc; I a, b; H inst, icon, cursor, brush; const char *menu, *name; } k = {0, proc, 0, 0, GetModuleHandleA(0), 0, 0, (H)6, 0, "FocusTest"};
    char *c = GetCommandLineA(); I msg[12]; H w;
    while (*c) c++;
    RegisterClassA(&k);
    if (c[-1] == 'r')  // helper
    {
        w = CreateWindowExA(0x80088, "FocusTest", "helper", 0x86000000, 0, 0, 1, 1, 0, 0, k.inst, 0);
        SetLayeredWindowAttributes(w, 0, 1, 2);
        ShowWindow(w, 4);
    }
    else if (c[-1] == 't') SetTimer(CreateWindowExA(0, "FocusTest", "front", 0x10cf0000, 200, 200, 400, 300, 0, 0, k.inst, 0), 1, 6000, 0);
    else CreateWindowExA(0, "FocusTest", "back", 0x10cf0000, 100, 100, 400, 300, 0, 0, k.inst, 0);
    while (GetMessageA(msg, 0, 0, 0) > 0) DispatchMessageA(msg);
    ExitProcess(0);
}
