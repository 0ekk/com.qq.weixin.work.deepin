// Duplicate handles out of processes that are just ending, as Chromium's browser process does with its renderers. wineserver lets a thread of the other
// process do that work; if the process ended in the middle of it, the caller was never woken. In WeCom that froze all web pages, then mail, then the
// main window. Prints "ok" after ROUNDS child processes, or "HANG" if a call does not return within 5 seconds.
// Needs no Windows headers: clang --target=i686-windows-gnu -ffreestanding -c, then ld -m i386pe -e _start with kernel32 and user32. Usage: apc.exe ROUNDS
typedef void *H; typedef unsigned int U; typedef int I;
#define W __stdcall
#define IMP __declspec(dllimport)
IMP char* W GetCommandLineA(void); IMP void W ExitProcess(U); IMP void W Sleep(U); IMP H W GetStdHandle(U); IMP I W WriteFile(H,const void*,U,U*,void*);
IMP U W GetModuleFileNameA(H,char*,U); IMP I W CreateProcessA(const char*,char*,void*,void*,I,U,void*,const char*,void*,void*); IMP I W TerminateProcess(H,U);
IMP H W GetCurrentProcess(void); IMP H W CreateThread(void*,U,void*,void*,U,U*); IMP H W CreateEventA(void*,I,I,const char*); IMP U W WaitForSingleObject(H,U);
IMP I W DuplicateHandle(H,H,H,H*,U,I,U); IMP I W CloseHandle(H); IMP I __cdecl wsprintfA(char*,const char*,...);
static volatile U round, calls; static U rounds;
static void say(const char *s){ U n=0,w; while(s[n])n++; WriteFile(GetStdHandle(-11),s,n,&w,0); }
static U W waiter(void *event){ return WaitForSingleObject(event,-1); }
static U W work(void *unused){
  static char path[600],cmd[700]; static U si[17]; H pi[4],ev=CreateEventA(0,1,0,0),there,here; GetModuleFileNameA(0,path,600);
  for(round=0;round<rounds;round++){ si[0]=68; wsprintfA(cmd,"\"%s\" c%d",path,round%8);
    if(!CreateProcessA(path,cmd,0,0,0,0,0,0,si,pi)){ say("no child\n"); ExitProcess(2); }
    while(DuplicateHandle(GetCurrentProcess(),ev,pi[0],&there,0,0,2) && DuplicateHandle(pi[0],there,GetCurrentProcess(),&here,0,0,3)){ CloseHandle(here); calls++; }
    WaitForSingleObject(pi[0],-1); CloseHandle(pi[0]); CloseHandle(pi[1]); }
  return 0; }
void __cdecl start(void){
  char *c=GetCommandLineA(),b[100]; U i,last=0,still=0; H t; if(*c=='"'){ c++; while(*c&&*c!='"')c++; if(*c)c++; } else while(*c&&*c!=' ')c++; while(*c==' ')c++;
  if(*c=='c'){ H ev=CreateEventA(0,1,0,0); for(i=0;i<4;i++) CreateThread(0,0,waiter,ev,0,0); Sleep(5+(c[1]-'0')); TerminateProcess(GetCurrentProcess(),0); }
  while(*c>='0'&&*c<='9') rounds=rounds*10+*c++-'0';
  t=CreateThread(0,0,work,0,0,0);
  while(WaitForSingleObject(t,100)){ if(calls+round!=last){ last=calls+round; still=0; } else if(++still==50){ wsprintfA(b,"HANG in round %d after %d calls\n",round,calls); say(b); ExitProcess(1); } }
  wsprintfA(b,"ok: %d processes, %d calls\n",round,calls); say(b); ExitProcess(0); }
