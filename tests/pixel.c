// Prints the pixels (AARRGGBB) of the top-level window with a certain name at points relative to its body, the biggest window without alpha channel in the
// frame that our Wine makes. Usage: pixel NAME X Y [X Y ...]. Build: gcc pixel.c -lX11
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int ignore(Display *d, XErrorEvent *e) { return 0; }
int main(int argc, char **argv)
{
    Display *d = XOpenDisplay(0);
    Window root, parent, frame = 0, *kids = 0;
    unsigned n = 0, i;
    int left = 0, top = 0, best = 0;
    XWindowAttributes a;
    XSetErrorHandler(ignore);
    XQueryTree(d, DefaultRootWindow(d), &root, &parent, &kids, &n);
    for (i = 0; i < n; i++) {
        char *name = 0;
        if (XFetchName(d, kids[i], &name) && name && !strcmp(name, argv[1]) && XGetWindowAttributes(d, kids[i], &a) && a.map_state == IsViewable) frame = kids[i];
    }
    if (!frame || !XQueryTree(d, frame, &root, &parent, &kids, &n)) { puts("no window"); return 1; }
    for (i = 0; i < n; i++) {
        if (getenv("PIXEL_VERBOSE") && XGetWindowAttributes(d, kids[i], &a)) fprintf(stderr, "%lx %d,%d %dx%d depth %d map %d\n", kids[i], a.x, a.y, a.width, a.height, a.depth, a.map_state);
        if (XGetWindowAttributes(d, kids[i], &a) && a.depth == 24 && a.map_state != IsUnmapped && a.width * a.height > best)
            best = a.width * a.height, left = a.x, top = a.y;
    }
    for (int k = 2; k + 1 < argc; k += 2) {
        XImage *im = XGetImage(d, frame, left + atoi(argv[k]), top + atoi(argv[k + 1]), 1, 1, AllPlanes, ZPixmap);
        if (im) printf("%08lx ", XGetPixel(im, 0, 0) & 0xffffffff); else printf("none ");
    }
    puts("");
}
