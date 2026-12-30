// SPDX-License-Identifier: MIT
#include "SDL_internal.h"
#include "video/SDL_sysvideo.h"
#include "video/SDL_surface_c.h"
#include "events/SDL_keyboard_c.h"
#include "events/SDL_mouse_c.h"
#include "events/SDL_windowevents_c.h"
#include <edos_display.h>

static EdosDisplay display;
static SDL_Window *active;
static SDL_Surface *surface;

static bool init(SDL_VideoDevice *dev) {
    SDL_DisplayMode mode={0};
    mode.format=SDL_PIXELFORMAT_XRGB8888;
    mode.w=fb_width() ? fb_width() : 640;
    mode.h=fb_height() ? fb_height() : 400;
    SDL_AddKeyboard(1,"EFI64-DOS keyboard");
    SDL_AddMouse(1,"EFI64-DOS mouse");
    return SDL_AddBasicVideoDisplay(&mode)!=0;
}
static void quit(SDL_VideoDevice *dev) {
    edos_display_close(&display);
}
static bool create(SDL_VideoDevice *dev, SDL_Window *w, SDL_PropertiesID props) {
    if (active || !edos_display_open(&display,w->w,w->h))
        return SDL_SetError("A foreground EFI64-DOS terminal with one window is required");
    active=w;
    return true;
}
static void show(SDL_VideoDevice *dev,SDL_Window *w) {
    SDL_SetKeyboardFocus(w);
    SDL_SetMouseFocus(w);
}
static void destroyFramebuffer(SDL_VideoDevice *dev,SDL_Window *w) {
    if (w!=active) return;
    if (surface && display.windowed) efi64dos_syscall(SYS_WINDOW_TTY,WT_SURFACE,0,0);
    SDL_DestroySurface(surface);
    surface=NULL;
}
static void destroy(SDL_VideoDevice *dev,SDL_Window *w) {
    if (w!=active) return;
    destroyFramebuffer(dev,w);
    edos_display_close(&display);
    active=NULL;
}
static bool framebuffer(SDL_VideoDevice *dev, SDL_Window *w,SDL_PixelFormat *format,void **pixels,int *pitch) {
    int width,height;
    if (!SDL_GetWindowSizeInPixels(w,&width,&height)) return false;
    if (width<1 || width>4096 || height<1 || height>4096) return SDL_SetError("Invalid surface size");
    destroyFramebuffer(dev,w);
    surface=SDL_CreateSurfaceZeroed(width,height,SDL_PIXELFORMAT_XRGB8888);
    if (!surface) return false;
    display.width=width;
    display.height=height;
    *format=surface->format;
    *pixels=surface->pixels;
    *pitch=surface->pitch;
    return true;
}
static bool update(SDL_VideoDevice *dev,SDL_Window *w,const SDL_Rect *rects,int n) {
    if (!surface || !edos_display_present(&display,w->title,surface->pixels,surface->pitch))
        return SDL_SetError("EFI64-DOS surface presentation failed");
    return true;
}
static void resize(SDL_VideoDevice *dev,SDL_Window *w) {
    SDL_SendWindowEvent(w,SDL_EVENT_WINDOW_RESIZED,w->pending.w,w->pending.h);
}
static SDL_Scancode scan(int k) {
    static const SDL_Scancode special[]={
        SDL_SCANCODE_UP,SDL_SCANCODE_DOWN,SDL_SCANCODE_LEFT,SDL_SCANCODE_RIGHT,
        SDL_SCANCODE_HOME,SDL_SCANCODE_END,SDL_SCANCODE_PAGEUP,SDL_SCANCODE_PAGEDOWN,
        SDL_SCANCODE_INSERT,SDL_SCANCODE_DELETE,SDL_SCANCODE_LSHIFT,SDL_SCANCODE_RSHIFT,
        SDL_SCANCODE_LCTRL,SDL_SCANCODE_RCTRL,SDL_SCANCODE_LALT,SDL_SCANCODE_RALT,
        SDL_SCANCODE_CAPSLOCK,SDL_SCANCODE_NUMLOCKCLEAR,SDL_SCANCODE_SCROLLLOCK,
        SDL_SCANCODE_PRINTSCREEN,SDL_SCANCODE_PAUSE
    };
    if (k>=KBD_UP && k<=KBD_PAUSE) return special[k-KBD_UP];
    if (k>=KBD_F1 && k<=KBD_F12) return SDL_SCANCODE_F1+k-KBD_F1;
    if (k>=KBD_KP1 && k<=KBD_KP9) return SDL_SCANCODE_KP_1+k-KBD_KP1;
    if (k==KBD_KP0) return SDL_SCANCODE_KP_0;
    if (k==KBD_KP_ENTER) return SDL_SCANCODE_KP_ENTER;
    return SDL_GetScancodeFromKey(k,NULL);
}
static void pump(SDL_VideoDevice *dev) {
    OsWindowEvent e;
    for (int i=0;i<64 && active && edos_display_poll(&display,&e);i++) {
        if (e.type==OS_KEY) {
            SDL_Scancode sc=scan(e.a);
            SDL_SendKeyboardKey(0,1,e.a,sc,e.b!=0);
            if (e.b && SDL_TextInputActive(active)) {
                SDL_Keycode ch=SDL_GetKeyFromScancode(sc,SDL_GetModState(),false);
                if (ch>=32 && ch<127) SDL_SendKeyboardText((char[]){(char)ch,0});
            }
        } else if (e.type==OS_POINTER) {
            display.x=e.a&65535; display.y=e.a>>16;
            SDL_SendMouseMotion(0,active,1,false,display.x,display.y);
            static const Uint8 map[]={SDL_BUTTON_LEFT,SDL_BUTTON_RIGHT,SDL_BUTTON_MIDDLE};
            for (int b=0;b<3;b++) if ((display.buttons^e.b)&(1<<b))
                SDL_SendMouseButton(0,active,1,map[b],(e.b&(1<<b))!=0);
            display.buttons=e.b;
        } else if (e.type==OS_WINDOW_CLOSE) SDL_SendWindowEvent(active,SDL_EVENT_WINDOW_CLOSE_REQUESTED,0,0);
        else if (e.type==OS_RESIZE && (active->flags&SDL_WINDOW_RESIZABLE))
            SDL_SendWindowEvent(active,SDL_EVENT_WINDOW_RESIZED,e.a,e.b);
    }
}
static void dispose(SDL_VideoDevice *dev) { SDL_free(dev); }
static SDL_VideoDevice *device(void) {
    SDL_VideoDevice *d=SDL_calloc(1,sizeof *d);
    if (!d) return NULL;
    d->VideoInit=init;
    d->VideoQuit=quit;
    d->CreateSDLWindow=create;
    d->ShowWindow=show;
    d->DestroyWindow=destroy;
    d->SetWindowSize=resize;
    d->CreateWindowFramebuffer=framebuffer;
    d->UpdateWindowFramebuffer=update;
    d->DestroyWindowFramebuffer=destroyFramebuffer;
    d->PumpEvents=pump;
    d->free=dispose;
    return d;
}
VideoBootStrap PRIVATE_bootstrap={"efi64dos","EFI64-DOS software display",device,NULL,true};
