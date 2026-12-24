#define _POSIX_C_SOURCE 200809L
#include "scene_patient.h"
#include "image.h"
#include "patient.h"
#include "player.h"
#include "game.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <string.h>

/* =====================================================================
 *  CONFIG — adjust every coordinate and size here
 * ===================================================================== */

#define SCREEN_W 960
#define SCREEN_H 600

/* ---------- Back button (top-left, two sprites) ---------- */
#define BACK_BTN_X    12
#define BACK_BTN_Y    12
#define BACK_BTN_SIZE 48

/* ---------- Fonts: one size per text element ---------- */
#define FONT_DIALOGUE_SIZE      24
#define FONT_NAME_SIZE          19
#define FONT_DISEASE_SIZE       22
#define FONT_SYMPTOM_NAME_SIZE  16
#define FONT_INV_LABEL_SIZE     22
#define FONT_INV_COUNT_SIZE     18
#define FONT_NO_PATIENTS_SIZE   24
#define FONT_BACK_FALLBACK_SIZE 24

/* ---------- Patient animation ---------- */
#define PATIENT_ANIM_INTERVAL_MS 300
#define PATIENT_SPRITE_FRAMES    3

/* ---------- Patient sprite (right side) ---------- */
#define PATIENT_SPRITE_TRIM_W 200
#define PATIENT_SPRITE_TRIM_H 200
#define PATIENT_DRAW_X        580
#define PATIENT_DRAW_Y        70
#define PATIENT_BG_PAD        20

/* ---------- Dialogue box (right, under patient) ---------- */
#define DIALOGUE_X       480
#define DIALOGUE_Y       410
#define DIALOGUE_W       460
#define DIALOGUE_H       60
#define DIALOGUE_TEXT_CX 710
#define DIALOGUE_TEXT_Y  425

/* ---------- Paper (left) ---------- */
#define PAPER_X 30
#define PAPER_Y 50
#define PAPER_W 400
#define PAPER_H 500

/* ---------- Avatar photo (on paper) ---------- */
#define AVATAR_X             105
#define AVATAR_Y             113
#define AVATAR_SIZE          85
#define AVATAR_PAD           5
#define AVATAR_SHADOW_OFFSET 4

/* ---------- Patient text on paper ---------- */
#define INFO_NAME_X     235   /* first name x (last name uses same x) */
#define INFO_NAME_Y      100   /* first name y */
#define INFO_LAST_DY     24   /* last name y = INFO_NAME_Y + INFO_LAST_DY */

/* ---------- Symptom images: 2 x 2 grid on the paper ---------- */
#define SYMPTOM_IMG_SIZE    64

#define SYMPTOM_GRID_X0     155
#define SYMPTOM_GRID_X1     250
#define SYMPTOM_GRID_Y0     300
#define SYMPTOM_GRID_Y1     390

#define SYM_CELL_X(row) (((row) == 0) ? SYMPTOM_GRID_X0 : SYMPTOM_GRID_X1)
#define SYM_CELL_Y(col) (((col) == 0) ? SYMPTOM_GRID_Y0 : SYMPTOM_GRID_Y1)

/* Symptom names list — directly under the last name, no title */
#define SYMPTOM_LIST_X      240
#define SYMPTOM_LIST_Y      159
#define SYMPTOM_LIST_LINE_H  24

/* ---------- Misc text ---------- */
#define NO_PATIENTS_CX 480
#define NO_PATIENTS_Y  300

/* ---------- Inventory (bottom-right) ---------- */
#define INV_X             480
#define INV_Y             490
#define INV_W             460
#define INV_H             100
#define INV_SHADOW_OFFSET 5
#define INV_LABEL_DX      8
#define INV_LABEL_DY      -22
#define INV_SLOT_SIZE     60
#define INV_SLOT_PAD      6
#define INV_SLOT_PER_ROW  7
#define INV_SLOT_OFFSET_X 10
#define INV_SLOT_OFFSET_Y 10
#define INV_ICON_PAD      5
#define INV_COUNT_DX      16
#define INV_COUNT_DY      16

/* ---------- Colors ---------- */
static const SDL_Color COL_UI            = { 200, 200, 200, 255 };
static const SDL_Color COL_TEXT_BLACK    = {  50,  50,  50, 255 };
static const SDL_Color COL_TEXT_WHITE    = { 255, 255, 255, 255 };
static const SDL_Color COL_SPRITE_BG     = {   0,   0,   0, 180 };
static const SDL_Color COL_DIALOGUE_BG   = {   0,   0,   0, 180 };
static const SDL_Color COL_AVATAR_SHADOW = { 100, 100, 100, 150 };
static const SDL_Color COL_PHOTO_PAPER   = { 255, 255, 255, 255 };
static const SDL_Color COL_INV_SHADOW    = { 100, 100, 100, 150 };
static const SDL_Color COL_INV_BG        = {   0,   0,   0, 220 };
static const SDL_Color COL_INV_BORDER    = { 120, 120, 120, 255 };
static const SDL_Color COL_SLOT_BG       = {  20,  20,  20, 220 };
static const SDL_Color COL_SLOT_BORDER   = { 140, 140, 140, 255 };

/* =====================================================================
 *  Helpers
 * ===================================================================== */

static void use_color(Game *game, SDL_Color c) {
    SDL_SetRenderDrawColor(game->renderer, c.r, c.g, c.b, c.a);
}

static bool point_in_rect(int x, int y, SDL_Rect r) {
    return x >= r.x && x <= r.x + r.w &&
           y >= r.y && y <= r.y + r.h;
}

static SDL_Rect back_button_rect(void) {
    SDL_Rect r = { BACK_BTN_X, BACK_BTN_Y, BACK_BTN_SIZE, BACK_BTN_SIZE };
    return r;
}

static void draw_back_button(Game *game, bool pressed, SDL_Color fallback_color) {
    SDL_Rect br = back_button_rect();
    SDL_Texture *tex = pressed ? game->back_button_pressed : game->back_button;

    if (tex) {
        SDL_RenderCopy(game->renderer, tex, NULL, &br);
        return;
    }

    SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(game->renderer,
                           pressed ? 90 : 35,
                           pressed ? 90 : 35,
                           pressed ? 90 : 35, 220);
    SDL_RenderFillRect(game->renderer, &br);
    SDL_SetRenderDrawColor(game->renderer, 200, 200, 200, 255);
    SDL_RenderDrawRect(game->renderer, &br);

    text_draw_at(game->renderer, &game->text,
                 game->text.ui_path, FONT_BACK_FALLBACK_SIZE,
                 "<", br.x + 18, br.y + 12, fallback_color);
}

/* Item names — must match main.c item_textures[] order */
static const char *ITEM_NAMES[TOTAL_ITEM_TYPES] = {
    "item-1", "item-2", "item-3", "item-4", "item-5",
    "item-6", "item-7", "item-8", "item-9", "item-10",
    "item-11", "item-12", "item-13"
};

static int item_index_from_name(const char *name) {
    if (!name) return -1;
    for (int i = 0; i < TOTAL_ITEM_TYPES; i++) {
        if (strcmp(name, ITEM_NAMES[i]) == 0) return i;
    }
    return -1;
}

static void draw_item_icon(Game *game, SDL_Rect inner, const char *name) {
    int idx = item_index_from_name(name);
    if (idx >= 0 && game->item_textures[idx]) {
        int size = inner.w < inner.h ? inner.w : inner.h;
        SDL_Rect sq = {
            inner.x + (inner.w - size) / 2,
            inner.y + (inner.h - size) / 2,
            size,
            size
        };
        SDL_RenderCopy(game->renderer, game->item_textures[idx], NULL, &sq);
    }
}

/* =====================================================================
 *  Scene
 * ===================================================================== */

SceneType patient_scene_run(Game *game) {
    static bool was_in = false;
    static bool mouse_was_down = false;
    static bool back_btn_armed = false;
    if (!was_in) {
        mouse_was_down = false;
        back_btn_armed = false;
        was_in = true;
    }

    if (game->scene_patient_bg)
        image_draw_fullscreen(game->renderer, game->scene_patient_bg);
    else {
        SDL_SetRenderDrawColor(game->renderer, 10, 10, 40, 255);
        SDL_RenderClear(game->renderer);
    }

    Patient *current_patient = queue_peek(game->patient_queue);
    SDL_Color ui_color   = COL_UI;
    SDL_Color text_black = COL_TEXT_BLACK;

    if (current_patient) {
        /* 1. Animate patient */
        static Uint32 last_tick = 0;
        Uint32 now = SDL_GetTicks();
        if (now - last_tick > PATIENT_ANIM_INTERVAL_MS) {
            current_patient->current_sprite =
                (current_patient->current_sprite + 1) % PATIENT_SPRITE_FRAMES;
            last_tick = now;
        }

        /* 2. Patient sprite on right with black background */
        SDL_Texture *sprite =
            current_patient->sprites[current_patient->current_sprite];
        if (sprite) {
            int w, h;
            SDL_QueryTexture(sprite, NULL, NULL, &w, &h);

            int draw_w = w - PATIENT_SPRITE_TRIM_W;
            int draw_h = h - PATIENT_SPRITE_TRIM_H;
            int draw_x = PATIENT_DRAW_X;
            int draw_y = PATIENT_DRAW_Y;

            SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);
            use_color(game, COL_SPRITE_BG);
            SDL_Rect bg_rect = {
                draw_x - PATIENT_BG_PAD,
                draw_y - PATIENT_BG_PAD,
                draw_w + 2 * PATIENT_BG_PAD,
                draw_h + 2 * PATIENT_BG_PAD
            };
            SDL_RenderFillRect(game->renderer, &bg_rect);

            SDL_Rect dest = { draw_x, draw_y, draw_w, draw_h };
            SDL_RenderCopy(game->renderer, sprite, NULL, &dest);
        }

        /* 3. Dialogue box */
        SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);
        use_color(game, COL_DIALOGUE_BG);
        SDL_Rect dialogue_bg = {
            DIALOGUE_X, DIALOGUE_Y, DIALOGUE_W, DIALOGUE_H
        };
        SDL_RenderFillRect(game->renderer, &dialogue_bg);

        text_draw_centered_at(game->renderer, &game->text,
                              game->text.ui_path, FONT_DIALOGUE_SIZE,
                              current_patient->dialogue,
                              DIALOGUE_TEXT_CX, DIALOGUE_TEXT_Y, ui_color);

        /* 4. Paper on left */
        if (game->paper_bg) {
            SDL_Rect paper_dest = { PAPER_X, PAPER_Y, PAPER_W, PAPER_H };
            SDL_RenderCopy(game->renderer, game->paper_bg, NULL, &paper_dest);

            /* Avatar photo */
            SDL_Texture *avatar = current_patient->sprites[0];
            if (avatar) {
                int av_x = AVATAR_X;
                int av_y = AVATAR_Y;
                int photo_size = AVATAR_SIZE + 2 * AVATAR_PAD;

                SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);

                use_color(game, COL_AVATAR_SHADOW);
                SDL_Rect shadow_rect = {
                    av_x + AVATAR_SHADOW_OFFSET,
                    av_y + AVATAR_SHADOW_OFFSET,
                    photo_size, photo_size
                };
                SDL_RenderFillRect(game->renderer, &shadow_rect);

                use_color(game, COL_PHOTO_PAPER);
                SDL_Rect photo_bg = { av_x, av_y, photo_size, photo_size };
                SDL_RenderFillRect(game->renderer, &photo_bg);

                SDL_Rect avatar_rect = {
                    av_x + AVATAR_PAD, av_y + AVATAR_PAD,
                    AVATAR_SIZE, AVATAR_SIZE
                };
                SDL_RenderCopy(game->renderer, avatar, NULL, &avatar_rect);
            }

            /* First name */
            text_draw_at(game->renderer, &game->text,
                         game->text.ui_path, FONT_NAME_SIZE,
                         current_patient->first_name,
                         INFO_NAME_X, INFO_NAME_Y, text_black);

            /* Last name, directly under the first name */
            text_draw_at(game->renderer, &game->text,
                         game->text.ui_path, FONT_NAME_SIZE,
                         current_patient->last_name,
                         INFO_NAME_X, INFO_NAME_Y + INFO_LAST_DY, text_black);

            /* Symptom names list — no title */
            for (int i = 0; i < current_patient->disease_count; i++) {
                Disease *d = &current_patient->diseases[i];
                text_draw_at(game->renderer, &game->text,
                             game->text.ui_path, FONT_SYMPTOM_NAME_SIZE,
                             d->name,
                             SYMPTOM_LIST_X,
                             SYMPTOM_LIST_Y + i * SYMPTOM_LIST_LINE_H,
                             text_black);
            }

            /* Symptom images: 2 x 2 grid (0 TL, 1 TR, 2 BL, 3 BR) */
            for (int i = 0; i < current_patient->disease_count &&
                            i < MAX_SYMPTOMS; i++) {
                Disease *d = &current_patient->diseases[i];
                int col = i % 2;
                int row = i / 2;

                int box_x = SYM_CELL_X(col);
                int box_y = SYM_CELL_Y(row);

                if (d->image) {
                    SDL_Rect img_rect = {
                        box_x, box_y,
                        SYMPTOM_IMG_SIZE, SYMPTOM_IMG_SIZE
                    };
                    SDL_RenderCopy(game->renderer, d->image, NULL, &img_rect);
                }
            }
        }
    } else {
        text_draw_centered_at(game->renderer, &game->text,
                              game->text.ui_path, FONT_NO_PATIENTS_SIZE,
                              "No patients in queue.",
                              NO_PATIENTS_CX, NO_PATIENTS_Y, ui_color);
    }

    /* 5. Inventory bottom-right */
    SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);

    use_color(game, COL_INV_SHADOW);
    SDL_Rect inv_shadow = {
        INV_X + INV_SHADOW_OFFSET,
        INV_Y + INV_SHADOW_OFFSET,
        INV_W, INV_H
    };
    SDL_RenderFillRect(game->renderer, &inv_shadow);

    use_color(game, COL_INV_BG);
    SDL_Rect inv_rect = { INV_X, INV_Y, INV_W, INV_H };
    SDL_RenderFillRect(game->renderer, &inv_rect);

    use_color(game, COL_INV_BORDER);
    SDL_RenderDrawRect(game->renderer, &inv_rect);

    text_draw_at(game->renderer, &game->text,
                 game->text.ui_path, FONT_INV_LABEL_SIZE,
                 "Inventory:", INV_X + INV_LABEL_DX, INV_Y + INV_LABEL_DY,
                 ui_color);

    if (game->player) {
        for (int i = 0; i < game->player->item_count; i++) {
            int col = i % INV_SLOT_PER_ROW;
            int row = i / INV_SLOT_PER_ROW;
            SDL_Rect r = {
                INV_X + INV_SLOT_OFFSET_X
                      + col * (INV_SLOT_SIZE + INV_SLOT_PAD),
                INV_Y + INV_SLOT_OFFSET_Y
                      + row * (INV_SLOT_SIZE + INV_SLOT_PAD),
                INV_SLOT_SIZE,
                INV_SLOT_SIZE
            };

            use_color(game, COL_SLOT_BG);
            SDL_RenderFillRect(game->renderer, &r);
            use_color(game, COL_SLOT_BORDER);
            SDL_RenderDrawRect(game->renderer, &r);

            SDL_Rect inner = {
                r.x + INV_ICON_PAD, r.y + INV_ICON_PAD,
                r.w - 2 * INV_ICON_PAD, r.h - 2 * INV_ICON_PAD
            };
            draw_item_icon(game, inner, game->player->items[i].name);

            if (game->player->items[i].amount > 1) {
                char buf[16];
                snprintf(buf, sizeof(buf), "%d",
                         game->player->items[i].amount);
                SDL_Color c = COL_TEXT_WHITE;
                text_draw_at(game->renderer, &game->text,
                             game->text.ui_path, FONT_INV_COUNT_SIZE,
                             buf,
                             r.x + r.w - INV_COUNT_DX,
                             r.y + r.h - INV_COUNT_DY, c);
            }
        }
    }

    /* 6. Back button (top-left, two sprites) */
    int mx = game_get_mouse_x(game);
    int my = game_get_mouse_y(game);
    Uint32 mbtn = SDL_GetMouseState(NULL, NULL);
    bool down = (mbtn & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;

    bool over_back = point_in_rect(mx, my, back_button_rect());
    bool back_visual_pressed = back_btn_armed && over_back && down;
    draw_back_button(game, back_visual_pressed, ui_color);

    if (down && !mouse_was_down && over_back) {
        back_btn_armed = true;
    }
    if (!down && mouse_was_down) {
        bool go_back = back_btn_armed && over_back;
        back_btn_armed = false;
        if (go_back) {
            mouse_was_down = false;
            was_in = false;
            return SCENE_CABIN;
        }
    }
    mouse_was_down = down;

    const Uint8 *keys = SDL_GetKeyboardState(NULL);
    if (keys[SDL_SCANCODE_ESCAPE] || keys[SDL_SCANCODE_C]) {
        back_btn_armed = false;
        was_in = false;
        return SCENE_CABIN;
    }

    return SCENE_PATIENT;
}
