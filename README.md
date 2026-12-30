# SDL3 on EFI64-DOS

This downstream video backend builds against [SDL](https://github.com/libsdl-org/SDL/tree/ba0ca277b2fbddb0f80eb8be520a657129bf63c2) in `SDL/upstream`. The SDK installs the SDL headers, static library and upstream zlib license. See the multimedia section of `system/README.md` for build instructions.

```cmake
find_package(SDL3 CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE SDL3::SDL3)
```

Use `SDL_Init(SDL_INIT_VIDEO)` and create one foreground window. Use an SDL window surface or request the `software` renderer. The `efi64dos` backend presents XRGB8888 pixels, translates keyboard and three-button mouse events and receives resize and close requests from Explorer. Text input currently handles printable ASCII. Use the main thread for all calls. Audio, controllers, GPU acceleration and worker threads are unavailable.

Run `SDLTEST` from a console or a GUI terminal. Move the pointer to position the crosshair and click to recolor the bars. Escape exits and prints input counts.
