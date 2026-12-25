// Does Wine hide the files that stand for NTFS streams? WeCom's drive makes eight of them per download. Run in Wine, in a directory that
// holds "old.txt" and "old.txt:com.tencent.wedrive.size" with the content "7", as earlier versions left them behind.
// Needs no Windows headers: clang --target=i686-windows-gnu -ffreestanding -c, then ld -m i386pe -e _start with kernel32.
typedef void *H; typedef unsigned U; typedef const unsigned short *WS;
#define F(r) __declspec(dllimport) r __stdcall
F(H) CreateFileW(WS, U, U, void *, U, U, H); F(int) WriteFile(H, const void *, U, U *, void *); F(int) ReadFile(H, void *, U, U *, void *);
F(int) CloseHandle(H); F(U) GetFileAttributesW(WS); F(int) DeleteFileW(WS); F(H) GetStdHandle(U); F(void) ExitProcess(U);
static int bad;
static U len(const char *s) { U n = 0; while (s[n]) n++; return n; }
static void say(const char *s) { U n; WriteFile(GetStdHandle(-11), s, len(s), &n, 0); }
static void check(const char *what, int ok) { say(ok ? "ok   " : "FAIL "); say(what); say("\n"); bad |= !ok; }
static int put(WS name, const char *s)
{
    U n = 0; H h = CreateFileW(name, 0x40000000, 0, 0, 2, 0, 0);
    if (h == (H)-1) return 0;
    WriteFile(h, s, len(s), &n, 0); CloseHandle(h);
    return n == len(s);
}
static int is(WS name, const char *s)
{
    char b[64]; U n = 0, i; H h = CreateFileW(name, 0x80000000, 0, 0, 3, 0, 0);
    if (h == (H)-1) return 0;
    ReadFile(h, b, 64, &n, 0); CloseHandle(h);
    for (i = 0; i < n; i++) if (b[i] != s[i]) return 0;
    return n == len(s);
}
void start(void)
{
    static const unsigned short name[] = L"\x6587\x4ef6 a.txt", size[] = L"\x6587\x4ef6 a.txt:com.tencent.wedrive.size",
                                md5[] = L"\x6587\x4ef6 a.txt:com.tencent.wedrive.md5";
    check("missing stream", GetFileAttributesW(size) == -1u);
    check("file", put(name, "data"));
    check("write streams", put(size, "4") && put(md5, "abc"));
    check("read streams", is(size, "4") && is(md5, "abc") && is(name, "data"));
    check("overwrite", put(size, "55") && is(size, "55"));
    check("attributes", GetFileAttributesW(size) != -1u);
    check("hidden", GetFileAttributesW(L".\x6587\x4ef6 a.txt:com.tencent.wedrive.size") != -1u);
    check("delete", DeleteFileW(md5) && GetFileAttributesW(md5) == -1u);
    check("left from an earlier version", put(L"old.txt:com.tencent.wedrive.size", "8") && is(L"old.txt:com.tencent.wedrive.size", "8") &&
          GetFileAttributesW(L".old.txt:com.tencent.wedrive.size") == -1u);
    check("other streams", put(L"b.txt:Zone.Identifier", "x") && is(L"B.TXT:zone.identifier", "x") && GetFileAttributesW(L".b.txt:Zone.Identifier") != -1u);
    say(bad ? "FAILED\n" : "all passed\n");
    ExitProcess(bad);
}
