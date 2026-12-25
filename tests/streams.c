// Does Wine keep NTFS streams, "file:stream", with the file and without files of their own? WeCom's drive makes eight of them per download. Run in Wine, in a
// directory on a file system with extended attributes that holds "old.txt", "old.txt:com.tencent.wedrive.size" and ".old.txt:com.tencent.wedrive.md5", both
// with the content "7", as earlier versions left them behind. Afterwards no other name than these, "big.txt" and "b.txt" may contain a colon.
// Needs no Windows headers: clang --target=i686-windows-gnu -ffreestanding -c, then ld -m i386pe -e _start with kernel32.
typedef void *H; typedef unsigned U; typedef const unsigned short *WS;
#define F(r) __declspec(dllimport) r __stdcall
F(H) CreateFileW(WS, U, U, void *, U, U, H); F(int) WriteFile(H, const void *, U, U *, void *); F(int) ReadFile(H, void *, U, U *, void *);
F(int) CloseHandle(H); F(U) GetFileAttributesW(WS); F(int) DeleteFileW(WS); F(H) GetStdHandle(U); F(int) MoveFileW(WS, WS); F(int) CreateDirectoryW(WS, void *); F(U) GetLastError(void); F(U) GetFileSize(H, U *); F(void) ExitProcess(U);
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
// Writes and reads more than an extended attribute can hold.
static int big(WS name)
{
    static char b[100000]; U n = 0, i, ok; H h = CreateFileW(name, 0x40000000, 0, 0, 2, 0, 0);
    for (i = 0; i < sizeof(b); i++) b[i] = i * 7;
    WriteFile(h, b, sizeof(b), &n, 0); CloseHandle(h);
    h = CreateFileW(name, 0x80000000, 0, 0, 3, 0, 0);
    ok = GetFileSize(h, 0) == sizeof(b);
    for (i = 0; i < sizeof(b); i++) b[i] = 0;
    ReadFile(h, b, sizeof(b), &n, 0); CloseHandle(h);
    for (i = 0; i < n; i++) if (b[i] != (char)(i * 7)) return 0;
    return ok && n == sizeof(b);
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
    check("no file", GetFileAttributesW(L".\x6587\x4ef6 a.txt:com.tencent.wedrive.size") == -1u);
    check("empty stream", put(L"\x6587\x4ef6 a.txt:empty", "") && is(L"\x6587\x4ef6 a.txt:empty", "") && GetFileAttributesW(L"\x6587\x4ef6 a.txt:empty") != -1u);
    check("other case", is(L"\x6587\x4ef6 A.TXT:COM.Tencent.wedrive.size", "55"));
    check("create existing", CreateFileW(size, 0x40000000, 0, 0, 1, 0, 0) == (H)-1 && GetLastError() == 80 && is(size, "55"));
    check("delete", DeleteFileW(md5) && GetFileAttributesW(md5) == -1u && is(name, "data"));
    check("stream follows its file", MoveFileW(name, L"c.txt") && is(L"c.txt:com.tencent.wedrive.size", "55") && GetFileAttributesW(size) == -1u);
    check("stream ends with its file", DeleteFileW(L"c.txt") && put(L"c.txt", "new") && GetFileAttributesW(L"c.txt:com.tencent.wedrive.size") == -1u);
    check("directory", CreateDirectoryW(L"dir", 0) && put(L"dir:com.tencent.wedrive.root", "1") && is(L"dir:com.tencent.wedrive.root", "1"));
    check("long stream", put(L"big.txt", "x") && put(L"big.txt:s", "1") && big(L"big.txt:s") && put(L"big.txt:s", "2") && is(L"big.txt:s", "2"));
    check("left from earlier versions", is(L"old.txt:com.tencent.wedrive.size", "7") && is(L"old.txt:com.tencent.wedrive.md5", "7") &&
          put(L"old.txt:com.tencent.wedrive.size", "8") && is(L"old.txt:com.tencent.wedrive.size", "8") && GetFileAttributesW(L"old.txt:com.tencent.wedrive.inode") == -1u);
    check("stream without a file", put(L"b.txt:Zone.Identifier", "x") && is(L"B.TXT:zone.identifier", "x") && GetFileAttributesW(L".b.txt:Zone.Identifier") != -1u);
    say(bad ? "FAILED\n" : "all passed\n");
    ExitProcess(bad);
}
