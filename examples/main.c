// SPDX-License-Identifier: MIT
#include <SDL3/SDL.h>
#include <stdio.h>
int main(void) {
    SDL_Window *w=NULL;
    SDL_Renderer *r=NULL;
    int done=0,down=0,up=0,clicks=0;
    float x=210,y=150;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !(w=SDL_CreateWindow("SDL3 | Color study",420,280,SDL_WINDOW_RESIZABLE)) ||
        !(r=SDL_CreateRenderer(w,"software"))) goto fail;
    while (!done) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type==SDL_EVENT_QUIT || e.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED) done=1;
            if (e.type==SDL_EVENT_KEY_DOWN) {
                if (e.key.key==SDLK_ESCAPE) done=1;
                else down++;
            }
            if (e.type==SDL_EVENT_KEY_UP) up++;
            if (e.type==SDL_EVENT_MOUSE_BUTTON_DOWN) clicks++;
            if (e.type==SDL_EVENT_MOUSE_MOTION) { x=e.motion.x; y=e.motion.y; }
        }
        SDL_SetRenderDrawColor(r,16,26,51,255);
        SDL_RenderClear(r);
        SDL_SetRenderDrawColor(r,233,243,255,255);
        SDL_RenderDebugText(r,18,16,"SDL3   /   SOFTWARE RENDERER");
        SDL_RenderDebugTextFormat(r,18,37,"Key down %d   up %d   clicks %d",down,up,clicks);
        for (int i=0;i<12;i++) {
            SDL_FRect bar={18+i*32,64+i*6,28,164-i*6};
            SDL_SetRenderDrawColor(r,45+15*i,clicks%2?95:194,223-10*i,255);
            SDL_RenderFillRect(r,&bar);
        }
        SDL_SetRenderDrawColor(r,255,255,255,255);
        SDL_RenderLine(r,x-10,y,x+10,y);
        SDL_RenderLine(r,x,y-10,x,y+10);
        SDL_RenderDebugText(r,18,248,"Move mouse   Click to recolor   Esc to exit");
        if (!SDL_RenderPresent(r)) goto fail;
        SDL_Delay(20);
    }
    SDL_DestroyRenderer(r);
    SDL_DestroyWindow(w);
    SDL_Quit();
    printf("SDL3 down %d up %d clicks %d\n",down,up,clicks);
    return 0;
fail:
    printf("SDL error: %s\n",SDL_GetError());
    SDL_Quit();
    return 1;
}
