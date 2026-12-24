#include "scene_menu.h"
#include "image.h"
#include <SDL2/SDL.h>

#define MENU_ITEM_COUNT 2

/* ---------- Per-text font sizes (menu) ---------- */
#define FONT_MENU_TITLE_SIZE  48
#define FONT_MENU_ITEM_SIZE   32

static const char *menu_labels[MENU_ITEM_COUNT] = {
    "New Game",
    "Quit"
};

static int selected = 0;

SceneType menu_scene_run(Game *game) {
    static Uint32 last_tick = 0;
    static int current_frame = 0;
    Uint32 now = SDL_GetTicks();

    if (now - last_tick > 400) {
        current_frame = 1 - current_frame;
        last_tick = now;
    }

    if (current_frame == 0 && game->menu_option_1) {
        image_draw_fullscreen(game->renderer, game->menu_option_1);
    } else if (current_frame == 1 && game->menu_option_2) {
        image_draw_fullscreen(game->renderer, game->menu_option_2);
    } else {
        SDL_SetRenderDrawColor(game->renderer, 20, 10, 5, 255);
        SDL_RenderClear(game->renderer);
    }

    SDL_Color title_color = { 255, 230, 200, 255 };
    text_draw_centered_at(game->renderer, &game->text,
                          game->text.title_path, FONT_MENU_TITLE_SIZE,
                          "BRUTAL HOSPITAL", 250, 180, title_color);

    SDL_Color item_color     = { 200, 200, 200, 255 };
    SDL_Color selected_color = { 255, 50, 50, 255 };

    for (int i = 0; i < MENU_ITEM_COUNT; i++) {
        int y = 260 + i * 50;
        SDL_Color color = (i == selected) ? selected_color : item_color;
        text_draw_centered_at(game->renderer, &game->text,
                              game->text.menu_path, FONT_MENU_ITEM_SIZE,
                              menu_labels[i], 240, y, color);

        if (i == selected) {
            SDL_Rect marker = { 340, y + 12, 20, 20 };
            SDL_SetRenderDrawColor(game->renderer, 255, 30, 30, 255);
            SDL_RenderFillRect(game->renderer, &marker);
        }
    }

    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    static bool up_pressed = false;
    static bool down_pressed = false;
    static bool enter_pressed = false;

    if ((keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W]) && !up_pressed) {
        selected = (selected + MENU_ITEM_COUNT - 1) % MENU_ITEM_COUNT;
        up_pressed = true;
    } else if (!keys[SDL_SCANCODE_UP] && !keys[SDL_SCANCODE_W]) {
        up_pressed = false;
    }

    if ((keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S]) && !down_pressed) {
        selected = (selected + 1) % MENU_ITEM_COUNT;
        down_pressed = true;
    } else if (!keys[SDL_SCANCODE_DOWN] && !keys[SDL_SCANCODE_S]) {
        down_pressed = false;
    }

    if (keys[SDL_SCANCODE_RETURN] && !enter_pressed) {
        enter_pressed = true;
        if (selected == 1) return SCENE_QUIT;
        return SCENE_CABIN;
    } else if (!keys[SDL_SCANCODE_RETURN]) {
        enter_pressed = false;
    }

    if (keys[SDL_SCANCODE_ESCAPE]) {
        return SCENE_QUIT;
    }

    return SCENE_MENU;
}
