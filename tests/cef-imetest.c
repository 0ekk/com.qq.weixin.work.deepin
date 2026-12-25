// Show a web page with a text field in WeCom's own libcef.dll, inside a window of another process, as WeCom does. Run by ime.sh, next to a copy of
// libcef.dll: first with the argument "window" for the window, then without for the page.
// Declares the little that it needs of CEF's C interface. libcef.dll checks the sizes of two structures, so the right ones are found by trying.
typedef void *H; typedef unsigned int U; typedef int I; typedef unsigned short WC; typedef __SIZE_TYPE__ Z; typedef __PTRDIFF_TYPE__ L;
#define W __stdcall
#define IMP __declspec(dllimport)
IMP void W ExitProcess(U); IMP H W GetModuleHandleA(const char*); IMP H W LoadLibraryA(const char*); IMP void* W GetProcAddress(H,const char*); IMP unsigned short W RegisterClassA(void*); IMP L W DefWindowProcA(H,U,Z,L);
IMP H W CreateWindowExA(U,const char*,const char*,U,I,I,I,I,H,H,H,void*); IMP I W SetForegroundWindow(H); IMP H W GetStdHandle(U); IMP I W WriteFile(H,const void*,U,U*,void*); IMP H W SetFocus(H); IMP H W GetWindow(H,U); IMP H W FindWindowA(const char*,const char*); IMP void W Sleep(U); IMP const char* W GetCommandLineA(void); IMP I W GetMessageA(void*,H,U,U); IMP L W DispatchMessageA(void*); IMP I __cdecl wsprintfA(char*,const char*,...);
void *memset(void *d,I c,Z n){ volatile char *p=d; while(n--)*p++=c; return d; }
struct str { WC *s; Z len; void *dtor; }; struct wc { U style; void *proc; I a,b; H inst,icon,cur,brush; const char *menu,*name; };
static void say(const char *s){ U n=0,w; while(s[n])n++; WriteFile(GetStdHandle(-11),s,n,&w,0); }
static void W ref(void *p){} static I W rel(void *p){ return 0; } static I W one(void *p){ return 1; }
static L W proc(H w,U m,Z wp,L lp){ if(m==7){ H c=GetWindow(w,5); if(c) SetFocus(c); return 0; } if(m==2) ExitProcess(0); return DefWindowProcA(w,m,wp,lp); }
static struct { U ex; struct str name; U style; I x,y,w,h; H parent,menu; I off_screen[3]; H window; I alloy,rest[16]; } info;
static struct { Z size; I no_sandbox; char rest[2000]; } settings; static struct { Z size; char rest[2000]; } browser; static struct { Z size; void *add,*release,*has1,*hasn; } client={sizeof(client),ref,rel,one,one};
static void window(void){ static char msg[64]; struct wc k={0,proc}; k.inst=GetModuleHandleA(0); k.brush=(H)6; k.name="ImeTest"; RegisterClassA(&k);
  SetForegroundWindow(CreateWindowExA(0,"ImeTest","imetest",0x12cf0000,200,120,700,500,0,0,k.inst,0)); while(GetMessageA(msg,0,0,0)>0) DispatchMessageA(msg); }
void __cdecl start(void){
  static WC url[]=L"data:text/html,<body style='margin:0;background:%23eef'><textarea autofocus style='position:absolute;left:200px;top:150px;width:300px;height:90px;font:20px sans-serif'></textarea>";
  H me=GetModuleHandleA(0),dll,top; H args=me; const char *c=GetCommandLineA(); struct str u={url,sizeof(url)/2-1}; I r; char b[80];
  I (__cdecl *exec)(void*,void*,void*); I (__cdecl *init)(void*,void*,void*,void*); I (__cdecl *create)(void*,void*,void*,void*,void*,void*); void (__cdecl *loop)(void);
  while(*c) c++; if(c[-1]=='w') window(); dll=LoadLibraryA("libcef.dll");
  if(!dll){ say("no libcef\n"); ExitProcess(2); }
  exec=GetProcAddress(dll,"cef_execute_process"); init=GetProcAddress(dll,"cef_initialize"); create=GetProcAddress(dll,"cef_browser_host_create_browser"); loop=GetProcAddress(dll,"cef_run_message_loop");
  if((r=exec(&args,0,0))>=0) ExitProcess(r);
  settings.no_sandbox=1; for(r=0,settings.size=100;!r&&settings.size<sizeof(settings);settings.size+=4) r=init(&args,&settings,0,0); wsprintfA(b,"cef_initialize %d size %d\n",r,(I)settings.size-4); say(b); if(!r) ExitProcess(3);
  while(!(top=FindWindowA("ImeTest",0))) Sleep(100);
  info.style=0x52000000; info.w=692; info.h=466; info.parent=top; info.alloy=2; for(r=0,browser.size=60;!r&&browser.size<sizeof(browser);browser.size+=4) r=create(&info,&client,&u,&browser,0,0); wsprintfA(b,"create_browser %d size %d\n",r,(I)browser.size-4); say(b); loop(); ExitProcess(0); }
