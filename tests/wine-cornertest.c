// Checks the title bar clipping of the shim. The windows are never mapped. The name contains "wine" on purpose.
#include <X11/Xlib.h>
#include <X11/extensions/shape.h>
#include <stdio.h>
#include <stdlib.h>
static Display *d, *t2; static int bad;  // d: Wine's drawing connection, t2: the one of the window's thread
static int on_error(Display *e, XErrorEvent *x){ if (e != d) { printf("FAIL X error %d on the thread connection\n", x->error_code); bad = 1; } return 0; }
static Window mk(Window p, int x, int y, int w, int h, int depth, Visual *v, Colormap c){ XSetWindowAttributes a={.border_pixel=0,.colormap=c,.override_redirect=1}; return XCreateWindow(d,p,x,y,w,h,0,depth,InputOutput,v,CWBorderPixel|CWColormap|CWOverrideRedirect,&a); }
static Pixmap mask(int w,int h,int r){ Pixmap m=XCreatePixmap(d,DefaultRootWindow(d),w,h,1); XGCValues g={.foreground=0}; GC gc=XCreateGC(d,m,GCForeground,&g); XFillRectangle(d,m,gc,0,0,w,h); XSetForeground(d,gc,1); XFillRectangle(d,m,gc,r,0,w-2*r,h); XFillRectangle(d,m,gc,0,r,w,h-2*r); XFreeGC(d,gc); return m; }
static void clip(Window w,const char*what,int shaped,int width){ Bool b,c; int x,y; unsigned W,H,cw,ch; XShapeQueryExtents(d,w,&b,&x,&y,&W,&H,&c,&x,&y,&cw,&ch); int n=0,o,ok; XRectangle*r=XShapeGetRectangles(d,w,ShapeClip,&n,&o); ok=c==shaped&&(!shaped||(n&&r[0].x==10&&r[0].width==width-20&&(int)cw==width)); printf("%s %s (clip %d, first row %dx+%d)\n",ok?"ok  ":"FAIL",what,c,n?r[0].width:0,n?r[0].x:0); bad|=!ok; }
int main(void){ d=XOpenDisplay(0); t2=XOpenDisplay(0); XSetErrorHandler(on_error); XVisualInfo vi; XMatchVisualInfo(d,DefaultScreen(d),32,TrueColor,&vi); Colormap c32=XCreateColormap(d,DefaultRootWindow(d),vi.visual,AllocNone); int s=DefaultScreen(d);
  Window f=mk(DefaultRootWindow(d),0,0,600,400,32,vi.visual,c32), b=mk(f,0,0,600,400,DefaultDepth(d,s),DefaultVisual(d,s),DefaultColormap(d,s)), sh=mk(f,-18,-18,636,436,32,vi.visual,c32), t=mk(f,0,0,600,28,32,vi.visual,c32), lone=mk(DefaultRootWindow(d),0,0,300,28,32,vi.visual,c32);
  #define SET(w,m) XShapeCombineMask(d,w,ShapeBounding,0,0,m,ShapeSet)
  SET(b,mask(600,400,10)); clip(t,"body rounded",1,600); clip(b,"body itself untouched",0,0); clip(sh,"shadow untouched",0,0);
  SET(t,mask(600,28,0)); clip(t,"title bar redrawn",1,600);
  XResizeWindow(d,b,900,500); XResizeWindow(d,t,900,28); XResizeWindow(d,f,900,500); SET(b,mask(900,500,10)); clip(t,"window grown",1,900);
  SET(b,None); clip(t,"maximized, body square",0,0); XResizeWindow(d,b,1900,1000); XResizeWindow(d,t,1900,28); clip(t,"grown while square",0,0);
  SET(b,mask(1900,1000,10)); clip(t,"rounded again",1,1900);
  // Real order when maximizing: the title bar is redrawn first, then the thread connection sets the body's shape.
  #define RECTS(w,W,H) do { XRectangle q[2]={{10,0,(W)-20,10},{0,10,W,(H)-10}}; XShapeCombineRectangles(t2,w,ShapeBounding,0,0,q,2,ShapeSet,YXBanded); } while(0)
  XResizeWindow(d,b,2500,1400); XResizeWindow(d,t,2500,28); SET(t,mask(2500,28,0)); XSync(d,0); RECTS(b,2500,1400); clip(t,"maximized by the window's thread",1,2500);
  XResizeWindow(d,b,1080,760); XResizeWindow(d,t,1080,28); SET(t,mask(1080,28,0)); XSync(d,0); RECTS(b,1080,760); clip(t,"restored by the window's thread",1,1080);
  XShapeCombineMask(t2,b,ShapeBounding,0,0,None,ShapeSet); clip(t,"made square by the window's thread",0,0); RECTS(b,1080,760);
  XDestroyWindow(d,t); SET(b,mask(1900,1000,10)); RECTS(b,1900,1000); XSync(t2,0); SET(lone,mask(300,28,5)); clip(lone,"separate top-level untouched",0,0); XSync(d,0);
  puts(bad?"FAILED":"all passed"); return bad; }
