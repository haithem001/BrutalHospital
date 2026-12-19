#ifndef SPRITE_H
#define SPRITE_H

#include <SDL2/SDL.h>
#include <stdbool.h>

typedef struct {
    SDL_Texture *texture;    /* the whole sprite sheet */
    int frame_width;         /* width of one frame in pixels */
    int frame_height;        /* height of one frame in pixels */
    int frame_count;         /* how many frames in the sheet */
    int frames_per_row;      /* frames per horizontal row (for multi-row sheets) */
} SpriteSheet;

typedef struct {
    SpriteSheet *sheet;      /* which sheet to play */
    int current_frame;       /* 0 .. frame_count-1 */
    float time_accumulator;  /* seconds spent on current frame */
    float frame_duration;    /* how many seconds each frame lasts */
    bool loops;              /* restart when done, or stop on last frame */
    bool finished;           /* true when a non-looping animation reaches the end */
} Animation;

/* Load a sprite sheet. frames_per_row = how many frames fit horizontally. */
bool  sprite_load(SpriteSheet *sheet, SDL_Renderer *renderer,
                  const char *path, int frame_width, int frame_height,
                  int frames_per_row);

/* Free memory. */
void  sprite_free(SpriteSheet *sheet);

/* Initialize an animation to play the given sheet at `fps` frames per second. */
void  animation_init(Animation *anim, SpriteSheet *sheet, float fps, bool loops);

/* Call once per frame. `delta_time` is seconds since last call (≈ 0.016). */
void  animation_update(Animation *anim, float delta_time);

/* Draw the current frame centered at (center_x, center_y). */
void  animation_draw_centered(SDL_Renderer *renderer, const Animation *anim,
                              int center_x, int center_y);

#endif
