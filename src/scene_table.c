#include "scene_table.h"
#include "image.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    int texture_index;
    int amount;
    bool active;
    SDL_Rect rect;
} TableItem;

#define MAX_TABLE_ITEMS 20
static TableItem table_items[MAX_TABLE_ITEMS];
static bool initialized = false;

void init_table_items() {
    SDL_Rect grid[4][5] = {
        {
            {100, 155, 101, 45},
            {292, 155, 101, 45},
            {401, 155, 101, 45},
            {510, 155, 101, 45},
            {619, 155, 101, 45}
        },
        {
            {149, 212, 117, 54},
            {274, 212, 117, 54},
            {399, 212, 117, 54},
            {524, 212, 117, 54},
            {649, 212, 117, 54}
        },
        {
            {124, 280, 131, 63},
            {263, 280, 131, 63},
            {402, 280, 131, 63},
            {541, 280, 131, 63},
            {680, 280, 131, 63}
        },
        {
            {107, 358, 150, 74},
            {265, 358, 150, 74},
            {423, 358, 150, 74},
            {581, 358, 150, 74},
            {739, 358, 150, 74}
        }
    };

    int index = 0;
    int tex_idx = 0;

    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 5; c++) {
            if (tex_idx >= 13) break; 

            table_items[index].texture_index = tex_idx;
            table_items[index].amount = (tex_idx % 4) + 1;
            table_items[index].rect = grid[r][c];
            table_items[index].active = true;

            index++;
            tex_idx++;
        }
    }
}

SceneType table_scene_run(Game *game) {
    if (!initialized) {
        init_table_items();
        initialized = true;
    }

    if (game->table_background) {
        image_draw_fullscreen(game->renderer, game->table_background);
    } else {
        SDL_SetRenderDrawColor(game->renderer, 50, 30, 20, 255);
        SDL_RenderClear(game->renderer);
    }

    SDL_Color ui_color = { 255, 255, 255, 255 };
    SDL_Color hover_color = { 255, 255, 100, 255 };
    
    int mouse_x = game_get_mouse_x(game);
    int mouse_y = game_get_mouse_y(game);
    bool clicked = false;

    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) return SCENE_QUIT;
        if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
            clicked = true;
        }
        if (event.type == SDL_KEYDOWN) {
            if (event.key.keysym.sym == SDLK_ESCAPE) {
                return SCENE_CABIN;
            }
        }
    }

    for (int i = 0; i < MAX_TABLE_ITEMS; i++) {
        if (!table_items[i].active) continue;

        bool is_hovered = (mouse_x >= table_items[i].rect.x && mouse_x <= table_items[i].rect.x + table_items[i].rect.w &&
                           mouse_y >= table_items[i].rect.y && mouse_y <= table_items[i].rect.y + table_items[i].rect.h);

        SDL_Texture *tex = game->item_textures[table_items[i].texture_index];
        if (tex) {
            int item_w = table_items[i].rect.h; 
            int item_h = table_items[i].rect.h;
            
            SDL_Rect dest = { 
                table_items[i].rect.x + (table_items[i].rect.w - item_w) / 2, 
                table_items[i].rect.y + (table_items[i].rect.h - item_h) / 2, 
                item_w, 
                item_h 
            };
            
            if (is_hovered) {
                SDL_SetTextureColorMod(tex, 255, 255, 150);
            } else {
                SDL_SetTextureColorMod(tex, 255, 255, 255);
            }

            SDL_RenderCopy(game->renderer, tex, NULL, &dest);
        }

        char amount_text[16];
        snprintf(amount_text, sizeof(amount_text), "x%d", table_items[i].amount);
        text_draw(game->renderer, game->text.ui_font, amount_text, 
                  table_items[i].rect.x + table_items[i].rect.w - 25, 
                  table_items[i].rect.y + table_items[i].rect.h - 20, 
                  is_hovered ? hover_color : ui_color);

        if (is_hovered && clicked) {
            char item_name[32];
            snprintf(item_name, sizeof(item_name), "Item_%d", table_items[i].texture_index);
            player_add_item(game->player, item_name, 1);
            table_items[i].amount--;
            
            if (table_items[i].amount <= 0) {
                table_items[i].active = false;
            }
        }
    }

    SDL_Rect inv_bg = { 0, 520, 960, 80 };
    SDL_SetRenderDrawColor(game->renderer, 20, 20, 20, 255);
    SDL_RenderFillRect(game->renderer, &inv_bg);
    SDL_SetRenderDrawColor(game->renderer, 100, 100, 100, 255);
    SDL_RenderDrawRect(game->renderer, &inv_bg);

    if (game->player) {
        for (int i = 0; i < game->player->item_count; i++) {
            char text[64];
            snprintf(text, sizeof(text), "%s x%d", game->player->items[i].name, game->player->items[i].amount);
            text_draw(game->renderer, game->text.ui_font, text, 20 + (i * 150), 540, ui_color);
        }
    }

    text_draw_centered(game->renderer, game->text.ui_font, 
                       "Click items to buy. Press ESC to leave", 480, 480, ui_color);



    return SCENE_TABLE;
}
