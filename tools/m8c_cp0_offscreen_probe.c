#include <SDL3/SDL.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "m8c_cp0/rect.h"

static bool write_rgb565(
    const char *path,
    const uint16_t *pixels,
    size_t count) {
  FILE *file = fopen(path, "wb");
  if (file == NULL) {
    return false;
  }
  const size_t written = fwrite(pixels, sizeof(uint16_t), count, file);
  fclose(file);
  return written == count;
}

int main(int argc, char **argv) {
  if (!SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen")) {
    fprintf(stderr, "failed to set offscreen video hint\n");
    return 1;
  }
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
    return 1;
  }

  SDL_Window *window = NULL;
  SDL_Renderer *renderer = NULL;
  if (!SDL_CreateWindowAndRenderer(
          "m8c offscreen probe",
          M8C_CP0_DISPLAY_WIDTH,
          M8C_CP0_DISPLAY_HEIGHT,
          SDL_WINDOW_HIDDEN,
          &window,
          &renderer)) {
    fprintf(stderr, "SDL_CreateWindowAndRenderer failed: %s\n", SDL_GetError());
    SDL_Quit();
    return 1;
  }

  SDL_Texture *target = SDL_CreateTexture(
      renderer,
      SDL_PIXELFORMAT_RGB565,
      SDL_TEXTUREACCESS_TARGET,
      M8C_CP0_DISPLAY_WIDTH,
      M8C_CP0_DISPLAY_HEIGHT);
  if (target == NULL) {
    fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 1;
  }

  const size_t pixel_count =
      M8C_CP0_DISPLAY_WIDTH * M8C_CP0_DISPLAY_HEIGHT;
  uint16_t *pixels = calloc(pixel_count, sizeof(uint16_t));
  if (pixels == NULL) {
    fprintf(stderr, "pixel allocation failed\n");
    return 1;
  }

  bool ok = SDL_SetRenderTarget(renderer, target) &&
            SDL_SetRenderDrawColor(renderer, 4, 8, 12, 255) &&
            SDL_RenderClear(renderer) &&
            SDL_SetRenderDrawColor(renderer, 240, 96, 24, 255) &&
            SDL_RenderFillRect(
                renderer,
                &(SDL_FRect){.x = 40, .y = 32, .w = 240, .h = 176});

  SDL_Surface *rgb_surface = NULL;
  if (ok) {
    SDL_Surface *surface = SDL_RenderReadPixels(renderer, NULL);
    if (surface == NULL) {
      ok = false;
    } else {
      rgb_surface = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGB565);
      SDL_DestroySurface(surface);
      if (rgb_surface == NULL ||
          rgb_surface->w != (int)M8C_CP0_DISPLAY_WIDTH ||
          rgb_surface->h != (int)M8C_CP0_DISPLAY_HEIGHT ||
          rgb_surface->pitch <
              (int)(M8C_CP0_DISPLAY_WIDTH * sizeof(uint16_t))) {
        ok = false;
      }
    }
  }
  if (ok) {
    for (size_t y = 0; y < M8C_CP0_DISPLAY_HEIGHT; ++y) {
      const uint16_t *row =
          (const uint16_t *)((const uint8_t *)rgb_surface->pixels +
                             y * (size_t)rgb_surface->pitch);
      for (size_t x = 0; x < M8C_CP0_DISPLAY_WIDTH; ++x) {
        pixels[y * M8C_CP0_DISPLAY_WIDTH + x] = row[x];
      }
    }
  }
  SDL_DestroySurface(rgb_surface);

  if (!ok) {
    fprintf(stderr, "offscreen rendering failed: %s\n", SDL_GetError());
  } else {
    uint64_t checksum = 1469598103934665603ull;
    for (size_t i = 0; i < pixel_count; ++i) {
      checksum ^= pixels[i];
      checksum *= 1099511628211ull;
    }
    printf("frame: %ux%u\n", M8C_CP0_DISPLAY_WIDTH,
           M8C_CP0_DISPLAY_HEIGHT);
    printf("rgb565: %zu bytes\n", pixel_count * sizeof(uint16_t));
    printf("checksum: %016llx\n", (unsigned long long)checksum);
    if (argc == 2) {
      ok = write_rgb565(argv[1], pixels, pixel_count);
      if (!ok) {
        fprintf(stderr, "failed to write %s\n", argv[1]);
      }
    }
  }

  free(pixels);
  SDL_DestroyTexture(target);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  return ok ? 0 : 1;
}
