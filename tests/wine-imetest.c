// Where does the candidate window of an input method appear? Editors announce the position in different ways; KIND is one of:
// s shown caret, w ImmSetCompositionWindow, c like Chromium (ImmSetCandidateWindow and a caret that is never shown), q like Qt (both), m shown caret and an old
// candidate position, x like c but in a child window of another process. Run by ime.sh. Needs no Windows headers.
typedef void *H; typedef unsigned int U; typedef int I; typedef unsigned short WC; typedef long L; typedef struct { I x,y; } P; typedef struct { I l,t,r,b; } R;
#define W __stdcall
#define IMP __declspec(dllimport)
IMP char* W GetCommandLineA(void); IMP void W ExitProcess(U); IMP H W GetStdHandle(U); IMP I W WriteFile(H,const void*,U,U*,void*); IMP H W GetModuleHandleA(const char*);
IMP H W CreateWindowExA(U,const char*,const char*,U,I,I,I,I,H,H,H,void*); IMP L W DefWindowProcA(H,U,U,L); IMP I W GetMessageA(void*,H,U,U); IMP I W TranslateMessage(void*);
IMP L W DispatchMessageA(void*); IMP unsigned short W RegisterClassA(void*); IMP I W CreateCaret(H,H,I,I); IMP I W ShowCaret(H); IMP I W SetCaretPos(I,I); IMP H W SetFocus(H);
IMP H W ImmGetContext(H); IMP I W ImmReleaseContext(H,H); IMP I W ImmSetCandidateWindow(H,void*); IMP I W ImmSetCompositionWindow(H,void*); IMP U W SetTimer(H,U,U,void*);
IMP I W SetForegroundWindow(H); IMP U W GetModuleFileNameA(H,char*,U); IMP I W CreateProcessA(const char*,char*,void*,void*,I,U,void*,const char*,void*,void*); IMP I __cdecl wsprintfA(char*,const char*,...); IMP I W ClientToScreen(H,P*);
struct wc { U style; void *proc; I a,b; H inst,icon,cur,brush; const char *menu,*name; };
struct cand { U index,style; P pos; R area; }; struct comp { U style; P pos; R area; };
static char kind; static H edit; static I step;
static void say(const char *s){ U n=0,w; while(s[n])n++; WriteFile(GetStdHandle(-11),s,n,&w,0); }
static void place(H w,I x,I y){ H imc=ImmGetContext(w); P p={x,y}; char b[100];
  if(kind=='c'){ struct cand a={0,0x40,{x,y}},e={0,0x80,{x,y},{x,y,x+1,y+20}}; ImmSetCandidateWindow(imc,&a); SetCaretPos(x,y); ImmSetCandidateWindow(imc,&e); }
  if(kind=='k'){ struct cand a={0,0x40,{x,y}}; ImmSetCandidateWindow(imc,&a); }
  if(kind=='q'){ struct comp f={2,{x,y}}; struct cand e={0,0x80,{x,y},{x,y,x+1,y+20}}; SetCaretPos(x,y); ImmSetCompositionWindow(imc,&f); ImmSetCandidateWindow(imc,&e); }
  if(kind=='m'){ struct cand a={0,0x40,{5,350}}; if(step==1) ImmSetCandidateWindow(imc,&a); SetCaretPos(x,y); }
  if(kind=='s') SetCaretPos(x,y);
  if(kind=='w'){ struct comp f={2,{x,y}}; ImmSetCompositionWindow(imc,&f); }
  ImmReleaseContext(w,imc); ClientToScreen(w,&p); wsprintfA(b,"kind %c: editor position %d,%d on the screen\n",kind,p.x,p.y); say(b); }
static L W proc(H w,U m,U wp,L lp){
  if(m==7 && w==edit){ CreateCaret(w,0,1,20); if(kind=='s'||kind=='m') ShowCaret(w); }
  if(m==0x113){ if(step<3) { step++; place(w,150+step*30,100+step*20); } return 0; }
  if(m==2) ExitProcess(0);
  return DefWindowProcA(w,m,wp,lp); }
void __cdecl start(void){ char *c=GetCommandLineA(); U msg[12],parent=0; struct wc k={0,proc}; H top; while(*c)c++; kind=c[-1]; c-=2; while(*c!=' ')c--; while(*++c>='0'&&*c<='9') parent=parent*10+*c-'0'; k.inst=GetModuleHandleA(0); k.brush=(H)6; k.name="ImeTest"; RegisterClassA(&k);
  top=parent?(H)parent:CreateWindowExA(0,"ImeTest","imetest",0x10cf0000,200,120,700,500,0,0,k.inst,0);
  if(kind=='x'){ static char path[600],cmd[700]; static U si[17]; U pi[4]; si[0]=68; GetModuleFileNameA(0,path,600); wsprintfA(cmd,"\"%s\" %uc",path,(U)top); CreateProcessA(path,cmd,0,0,1,0,0,0,si,pi); }
  else edit=CreateWindowExA(0,"ImeTest","",0x50000000,40,30,600,400,top,0,k.inst,0);
  if(!parent) SetForegroundWindow(top); if(edit){ SetFocus(edit); SetTimer(edit,1,1500,0); } while(GetMessageA(msg,0,0,0)>0){ TranslateMessage(msg); DispatchMessageA(msg); } ExitProcess(0); }
