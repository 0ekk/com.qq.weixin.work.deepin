// Imitate a WeCom menu: a popup that starts a few pixels high and grows. Run it in a KWin session with the settings of wine-wecom (WINE_X11_OWNED_FRAME=1)
// and look at the menu's window after a second: 160x128 at 200,200, with an input shape at the origin and the body inside the frame at 0,0. Repeat it; the faults
// that it was written for (a shape that stays small, a body moved out of its frame by the window manager) depended on timing.
// Needs no Windows headers: clang --target=i686-windows-gnu -ffreestanding -c, then ld -m i386pe -e _start with kernel32, user32, gdi32.
// Usage: menu.exe STYLE SHOW GROW LAST GAP -- STYLE: 0 tool window, 1 plain popup, 2 topmost popup; SHOW: 0 without, 1 with activation;
// GROW: 0 UpdateLayeredWindow, 1 SetWindowPos and UpdateLayeredWindow, 2 SetWindowPos then one late UpdateLayeredWindow, 3 one jump;
// LAST: 0 opaque picture, 1 transparent edge, 2 not layered but with rounded corners by SetWindowRgn after each size change (WeCom does this); GAP: 0 no pause, 1 12 ms between the steps
typedef void *H; typedef unsigned int U; typedef int I; typedef unsigned short WC;
#define W __stdcall
#define IMP __declspec(dllimport)
IMP char* W GetCommandLineA(void); IMP void W ExitProcess(U); IMP void W Sleep(U); IMP H W GetModuleHandleA(const char*); IMP U W GetTickCount(void);
IMP H W CreateWindowExA(U,const char*,const char*,U,I,I,I,I,H,H,H,void*); IMP I W ShowWindow(H,I); IMP I W SetWindowPos(H,H,I,I,I,I,U); IMP unsigned short W RegisterClassA(void*); IMP I W DefWindowProcA(H,U,U,I);
IMP I W UpdateLayeredWindow(H,H,void*,void*,H,void*,U,void*,U); IMP I W PeekMessageA(void*,H,U,U,U); IMP I W DispatchMessageA(void*);
IMP I W SetWindowRgn(H,H,I); IMP H W CreateRoundRectRgn(I,I,I,I,I,I); IMP H W CreateCompatibleDC(H); IMP H W SelectObject(H,H); IMP H W CreateDIBSection(H,const void*,U,void**,H,U); IMP I W DeleteObject(H);
struct wc { U style; void *proc; I a,b; H inst,icon,cur,bg; const char *menu,*name; }; struct bih { U size; I w,h; unsigned short planes,bpp; U comp,img; I xp,yp; U used,imp; };
static void pump(U ms){ U t=GetTickCount(); I m[8]; do { while(PeekMessageA(m,0,0,0,1)) DispatchMessageA(m); Sleep(2);} while(GetTickCount()-t<ms); }
static void frame(H w,I x,I y,I cx,I cy,I rows,I edge){
  static struct bih b; b.size=40;b.w=cx;b.h=-cy;b.planes=1;b.bpp=32; U *px; H dc=CreateCompatibleDC(0),bm=CreateDIBSection(dc,&b,0,(void**)&px,0,0); H old=SelectObject(dc,bm); I i,j;
  for(j=0;j<cy;j++)for(i=0;i<cx;i++) px[j*cx+i]= j<rows && !(edge && (i<4||i>=cx-4||j<4||j>=cy-4)) ? 0xff303030u : 0;
  I pos[2]={x,y},size[2]={cx,cy},src[2]={0,0}; unsigned char bf[4]={0,0,255,1}; UpdateLayeredWindow(w,0,pos,size,dc,src,0,bf,2); SelectObject(dc,old); DeleteObject(bm); }
void __cdecl start(void){
  char *c=GetCommandLineA(); while(*c)c++; I gap=c[-1]-'0',last=c[-3]-'0',grow=c[-5]-'0',show=c[-7]-'0',style=c[-9]-'0',h; H inst=GetModuleHandleA(0);
  static const U ex[]={0x80080,0x80000,0x80008}; struct wc k={3,DefWindowProcA,0,0,inst,0,0,(H)6,0,"MenuTest"}; RegisterClassA(&k);
  H main=CreateWindowExA(0,"MenuTest","main",0x10CF0000,100,100,600,400,0,0,inst,0); pump(300);
  H m=CreateWindowExA(last==2?ex[style]&~0x80000:ex[style],"MenuTest","menu",0x80000000,200,200,160,4,main,0,inst,0);
  if(last==2){ SetWindowRgn(m,CreateRoundRectRgn(0,0,161,5,8,8),1); ShowWindow(m,show?5:4); pump(gap?12:1);
    for(h=grow==3?128:16;h<=128;h+=16){ SetWindowPos(m,0,200,200,160,h,0x14); if(grow!=2||h==128) SetWindowRgn(m,CreateRoundRectRgn(0,0,161,h+1,8,8),1); if(gap)pump(12); }
    pump(1500); ExitProcess(0); }
  frame(m,200,200,160,4,2,0); ShowWindow(m,show?5:4); if(gap)pump(12);
  if(grow==3) frame(m,200,200,160,128,128,last);
  else for(h=16;h<=128;h+=16){ if(grow) SetWindowPos(m,0,200,200,160,h,0x14); if(grow<2||h==128) frame(m,200,200,160,h,h,last); if(gap)pump(12); }
  pump(1500); ExitProcess(0); }
