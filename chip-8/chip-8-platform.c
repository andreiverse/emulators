#include "SDL3/SDL_error.h"
#include "SDL3/SDL_events.h"
#include "SDL3/SDL_init.h"
#include "SDL3/SDL_render.h"
#include "SDL3/SDL_timer.h"
#include "SDL3/SDL_video.h"
#include <SDL3/SDL.h>
#include <stdint.h>

SDL_Window *window;
SDL_Renderer *renderer;
Uint64 frame_start_ticks;
Uint64 freq;

int key_to_chip8(SDL_Keycode key) {
  switch (key) {
  case SDLK_1:
    return 0x1;
  case SDLK_2:
    return 0x2;
  case SDLK_3:
    return 0x3;
  case SDLK_4:
    return 0xC;

  case SDLK_Q:
    return 0x4;
  case SDLK_W:
    return 0x5;
  case SDLK_E:
    return 0x6;
  case SDLK_R:
    return 0xD;

  case SDLK_A:
    return 0x7;
  case SDLK_S:
    return 0x8;
  case SDLK_D:
    return 0x9;
  case SDLK_F:
    return 0xE;

  case SDLK_Z:
    return 0xA;
  case SDLK_X:
    return 0x0;
  case SDLK_C:
    return 0xB;
  case SDLK_V:
    return 0xF;

  default:
    return -1;
  }
}

void quit_platform() {
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
}

void init_platform() {
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_Log("SDL_Init failed: %s", SDL_GetError());
    exit(1);
  }

  if (!SDL_CreateWindowAndRenderer("CHIP-8", 640, 320, 0, &window, &renderer)) {

    SDL_Log("Window creation failed: %s", SDL_GetError());
    SDL_Quit();
    exit(1);
  }

  frame_start_ticks = SDL_GetPerformanceCounter();
  freq = SDL_GetPerformanceFrequency();
}

#define SCALE 10

void render_platform(uint32_t video_buffer[64][32]) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

    for (int x = 0; x < 64; x++) {
        for (int y = 0; y < 32; y++) {
            if (video_buffer[x][y]) {
                SDL_FRect pixel = {
                    x * SCALE,
                    y * SCALE,
                    SCALE,
                    SCALE
                };

                SDL_RenderFillRect(renderer, &pixel);
            }
        }
    }

    SDL_RenderPresent(renderer);
}

int poll_platform(uint8_t keyboard[16], uint32_t video_buffer[64][32], unsigned frame_time) {
  SDL_Event event;

  while (SDL_PollEvent(&event)) {
    if (event.type == SDL_EVENT_QUIT) {
      quit_platform();
      return 1;
    }

    if (event.type == SDL_EVENT_KEY_DOWN) {
      int chip8key = key_to_chip8(event.key.key);
      if (chip8key != -1) keyboard[chip8key] = 1;
    }

    if (event.type == SDL_EVENT_KEY_UP) {
      int chip8key = key_to_chip8(event.key.key);
      if (chip8key != -1) keyboard[chip8key] = 0;
    }
  }

  render_platform(video_buffer);

  Uint64 frame_end_ticks = SDL_GetPerformanceCounter();
  Uint64 elapsed_ticks = frame_end_ticks - frame_start_ticks;

  // Convert performance ticks to nanoseconds
  Uint64 elapsed_ns = (elapsed_ticks * 1000000000) / freq;

  if (elapsed_ns < frame_time) {
    Uint64 remaining_ns = frame_time - elapsed_ns;

    // SDL3 high-precision delay handles the OS-sleep vs spin-lock split
    // natively!
    SDL_DelayPrecise(remaining_ns);
  }

  // Update the timestamp baseline for the next frame
  frame_start_ticks = SDL_GetPerformanceCounter();

  return 0;
}
