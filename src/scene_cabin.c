#include "scene_cabin.h"
#include "player.h"
#include "image.h"
#include <SDL2/SDL.h>
#include <stdio.h>

/* ---------- Per-text font sizes (cabin HUD) ---------- */
#define FONT_HEALTH_SIZE         24
#define FONT_STAMINA_SIZE        24
#define FONT_SCORE_SIZE          24
#define FONT_HINT_SIZE           24
#define FONT_INV_EMPTY_SIZE      24
#define FONT_INV_ITEM_SIZE       24

SceneType cabin_scene_run(Game *game) {
    if (game->player && game->player->x < 250) {
        game->near_table = true;
    } else {
        game->near_table = false;
    }

    if (game->player && game->player->x > 270) {
        game->near_patient = true;
    } else {
        game->near_patient = false;
    }

    if (game->near_table && game->cabin_map_desk) {
        image_draw_fullscreen(game->renderer, game->cabin_map_desk);
    }
    else if (game->near_patient && game->cabin_map_consult) {
        image_draw_fullscreen(game->renderer, game->cabin_map_consult);
    }
    else if (game->cabin_background) {
        image_draw_fullscreen(game->renderer, game->cabin_background);
    }
    else {
        SDL_SetRenderDrawColor(game->renderer, 30, 10, 10, 255);
        SDL_RenderClear(game->renderer);
    }

    SDL_Color ui_color = { 200, 200, 200, 255 };
    SDL_Color hint_color = { 255, 255, 100, 255 };

    if (game->player) {
        const Uint8 *keystate = SDL_GetKeyboardState(NULL);

        if (keystate[SDL_SCANCODE_Q]) {
            game->player->x -= 5;
            game->player->is_moving = true;
            game->player->facing = 0;
        }
        else if (keystate[SDL_SCANCODE_D]) {
            game->player->x += 5;
            game->player->is_moving = true;
            game->player->facing = 1;
        }
        else {
            game->player->is_moving = false;
        }

        if (game->player->x < 0) game->player->x = 0;
        if (game->player->x > 960 - 450) game->player->x = 960 - 450;

        player_draw(game->renderer, game->player);
    }

    if (game->player) {
        int health_pct = game->player->health;
        if (health_pct < 0) health_pct = 0;
        if (health_pct > 100) health_pct = 100;

        int red = 255 - ((health_pct * 255) / 100);
        int green = (health_pct * 255) / 100;

        SDL_Color health_ui_color = { red, green, 0, 255 };

        char health_text[64];
        snprintf(health_text, sizeof(health_text), "Health: %d", game->player->health);
        text_draw_at(game->renderer, &game->text,
                     game->text.ui_path, FONT_HEALTH_SIZE,
                     health_text, 20, 20, health_ui_color);

        char stamina_text[64];
        snprintf(stamina_text, sizeof(stamina_text), "Stamina: %d", game->player->stamina);
        text_draw_at(game->renderer, &game->text,
                     game->text.ui_path, FONT_STAMINA_SIZE,
                     stamina_text, 20, 60, ui_color);

        char score_text[64];
        snprintf(score_text, sizeof(score_text), "Score: %d", game->player->score);
        text_draw_at(game->renderer, &game->text,
                     game->text.ui_path, FONT_SCORE_SIZE,
                     score_text, 20, 100, ui_color);
    }

    if (game->near_table && !game->inventory_open) {
        text_draw_at(game->renderer, &game->text,
                     game->text.ui_path, FONT_HINT_SIZE,
                     "Press F to open table", 20, 560, hint_color);
    }

    if (game->near_patient && !game->inventory_open) {
        text_draw_at(game->renderer, &game->text,
                     game->text.ui_path, FONT_HINT_SIZE,
                     "Press F to consult patient", 20, 560, hint_color);
    }

    if (game->inventory_open) {
        SDL_Rect inv_bg = { 0, 520, 960, 80 };
        SDL_SetRenderDrawColor(game->renderer, 20, 20, 20, 255);
        SDL_RenderFillRect(game->renderer, &inv_bg);
        SDL_SetRenderDrawColor(game->renderer, 100, 100, 100, 255);
        SDL_RenderDrawRect(game->renderer, &inv_bg);

        if (game->player) {
            if (game->player->item_count == 0) {
                text_draw_centered_at(game->renderer, &game->text,
                                      game->text.ui_path, FONT_INV_EMPTY_SIZE,
                                      "Inventory Empty", 480, 540, ui_color);
            } else {
                for (int i = 0; i < game->player->item_count; i++) {
                    char item_text[64];
                    snprintf(item_text, sizeof(item_text), "%s x%d",
                             game->player->items[i].name,
                             game->player->items[i].amount);
                    text_draw_at(game->renderer, &game->text,
                                 game->text.ui_path, FONT_INV_ITEM_SIZE,
                                 item_text, 20 + (i * 150), 540, ui_color);
                }
            }
        }
    }

    const Uint8 *keys = SDL_GetKeyboardState(NULL);

    if (keys[SDL_SCANCODE_F]) {
        if (game->near_table) return SCENE_TABLE;
        if (game->near_patient) return SCENE_PATIENT;
    }

    static bool i_key_last_state = false;
    if (keys[SDL_SCANCODE_I] && !i_key_last_state) {
        game->inventory_open = !game->inventory_open;
    }
    i_key_last_state = keys[SDL_SCANCODE_I];

    if (keys[SDL_SCANCODE_ESCAPE]) {
        return SCENE_MENU;
    }

    return SCENE_CABIN;
}
