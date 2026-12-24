#define _POSIX_C_SOURCE 200809L
#include "scene_table.h"
#include "image.h"
#include "player.h"
#include "game.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCREEN_W 960
#define SCREEN_H 600
#define MAX_ZONES 32

/* ---------- Back button geometry ---------- */
#define BACK_BTN_X    12
#define BACK_BTN_Y    12
#define BACK_BTN_SIZE 48

#define TABLE_ICON_MIN 44
#define TABLE_ICON_MAX 64
#define TABLE_ICON_FACTOR 0.62f

/* Icon shade (multiplies texture RGB) */
#define SHADE_NORMAL 255
#define SHADE_HOVER  200
#define SHADE_DRAG   140

/* ---------- Per-text font sizes ---------- */
#define FONT_SLOT_COUNT_SIZE       18
#define FONT_TABLE_COUNT_SIZE      18
#define FONT_BACK_FALLBACK_SIZE    24
#define FONT_INV_LABEL_SIZE        22

/* ---------- Item names (index matches item_textures[]) ---------- */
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

/* ---------- Trapezoid grid (pixels, 4 rows x 5 cells) ---------- */
typedef struct {
    int y;
    int count;
    int xs[8];
} RowDef;

static const RowDef ROWS[4] = {
    { 146, 5, { 260, 360, 480, 590, 710 } },
    { 190, 5, { 240, 350, 480, 600, 740 } },
    { 260, 5, { 215, 357, 487, 629, 762 } },
    { 346, 5, {  200, 348, 480, 640, 795} }
};
#define NUM_ROWS 4

typedef struct {
    SDL_Rect rect;
    int row, col;
} Zone;

static Zone zones[MAX_ZONES];
static int zone_count = 0;

typedef struct {
    Item item;
    int zone;
} PlacedItem;

static PlacedItem placed[32];
static int placed_count = 0;
static bool zone_occupied[MAX_ZONES];

/* ---------- Drag / Click state ---------- */
#define DRAG_NONE 0
#define DRAG_INV  1
#define DRAG_GRID 2

static int  drag_type = DRAG_NONE;
static int  drag_inv_idx = -1;
static int  drag_placed_idx = -1;
static int  drag_off_x = 0, drag_off_y = 0;
static int  mouse_down_x = 0, mouse_down_y = 0;
static bool mouse_was_down = false;
static bool back_btn_armed = false;

/* ---------- Geometry ---------- */
static bool point_in_rect(int x, int y, SDL_Rect r) {
    return x >= r.x && x <= r.x + r.w &&
           y >= r.y && y <= r.y + r.h;
}

/* Inventory: ONE row, 5 columns, centered at bottom */
#define INV_COLS      5
#define INV_ROWS      1
#define INV_SLOT_SIZE 50
#define INV_SLOT_PAD  4
#define INV_PAD       10

static SDL_Rect inventory_box_rect(void) {
    int inner_w = INV_COLS * INV_SLOT_SIZE + (INV_COLS - 1) * INV_SLOT_PAD;
    int inner_h = INV_ROWS * INV_SLOT_SIZE + (INV_ROWS - 1) * INV_SLOT_PAD;
    SDL_Rect r;
    r.w = inner_w + INV_PAD * 2;
    r.h = inner_h + INV_PAD * 2;
    r.x = (SCREEN_W - r.w) / 2;
    r.y = SCREEN_H - r.h - 12;
    return r;
}

static SDL_Rect inventory_slot_rect(int i) {
    int col = i % INV_COLS;
    SDL_Rect box = inventory_box_rect();
    SDL_Rect r = {
        box.x + INV_PAD + col * (INV_SLOT_SIZE + INV_SLOT_PAD),
        box.y + INV_PAD,
        INV_SLOT_SIZE,
        INV_SLOT_SIZE
    };
    return r;
}

static SDL_Rect back_button_rect(void) {
    SDL_Rect r = { BACK_BTN_X, BACK_BTN_Y, BACK_BTN_SIZE, BACK_BTN_SIZE };
    return r;
}

/* Build the 20 cell rects from pixel ROWS */
static void build_zones(void) {
    zone_count = 0;
    for (int r = 0; r < NUM_ROWS; r++) {
        const RowDef *rd = &ROWS[r];

        int min_gap = 99999;
        for (int c = 1; c < rd->count; c++) {
            int g = rd->xs[c] - rd->xs[c - 1];
            if (g < min_gap) min_gap = g;
        }
        if (rd->count == 1) min_gap = 120;

        int y_top = (r == 0) ? rd->y - 35 : (rd->y + ROWS[r - 1].y) / 2;
        int y_bot = (r == NUM_ROWS - 1) ? rd->y + 35
                                        : (rd->y + ROWS[r + 1].y) / 2;
        int row_h = y_bot - y_top;

        int cw = (int)(min_gap * 0.92f);
        int ch = (int)(row_h  * 0.85f);

        for (int c = 0; c < rd->count; c++) {
            SDL_Rect rect;
            rect.w = cw;
            rect.h = ch;
            rect.x = rd->xs[c] - cw / 2;
            rect.y = rd->y - ch / 2;

            zones[zone_count].rect = rect;
            zones[zone_count].row  = r;
            zones[zone_count].col  = c;
            zone_count++;
        }
    }
}

/* Put the 13 supply items on the table at start */
static void init_table_items(void) {
    placed_count = 0;
    memset(zone_occupied, 0, sizeof(zone_occupied));

    for (int i = 0; i < TOTAL_ITEM_TYPES && i < zone_count; i++) {
        strncpy(placed[placed_count].item.name, ITEM_NAMES[i], 31);
        placed[placed_count].item.name[31] = '\0';
        placed[placed_count].item.amount = 1;
        placed[placed_count].zone = i;
        zone_occupied[i] = true;
        placed_count++;
    }
}

static int zone_at(int mx, int my) {
    for (int i = 0; i < zone_count; i++) {
        if (point_in_rect(mx, my, zones[i].rect)) return i;
    }
    return -1;
}

static int placed_index_for_zone(int z) {
    for (int i = 0; i < placed_count; i++) {
        if (placed[i].zone == z) return i;
    }
    return -1;
}

static int find_nearest_zone(int mx, int my) {
    int best = -1;
    long best_d2 = 999999;
    for (int i = 0; i < zone_count; i++) {
        if (zone_occupied[i]) continue;
        int cx = zones[i].rect.x + zones[i].rect.w / 2;
        int cy = zones[i].rect.y + zones[i].rect.h / 2;
        long dx = mx - cx;
        long dy = my - cy;
        long d2 = dx * dx + dy * dy;
        if (d2 < best_d2) { best_d2 = d2; best = i; }
    }
    return best;
}

static int find_first_free_zone(void) {
    for (int i = 0; i < zone_count; i++) {
        if (!zone_occupied[i]) return i;
    }
    return -1;
}

static int inventory_slot_at(int mx, int my) {
    for (int i = 0; i < INV_COLS; i++) {
        if (point_in_rect(mx, my, inventory_slot_rect(i))) return i;
    }
    return -1;
}

static void remove_inv_item(Player *p, int idx) {
    if (!p || idx < 0 || idx >= p->item_count) return;
    for (int i = idx; i < p->item_count - 1; i++)
        p->items[i] = p->items[i + 1];
    p->item_count--;
}

static bool inv_has_name(Player *p, const char *name) {
    if (!p || !name) return false;
    for (int i = 0; i < p->item_count; i++) {
        if (strcmp(p->items[i].name, name) == 0) return true;
    }
    return false;
}

static bool inv_can_add(Player *p, const char *name) {
    if (!p || !name) return false;
    if (inv_has_name(p, name)) return true;
    return p->item_count < INV_COLS;
}

/* ---------- Drawing ---------- */
static void draw_item_icon_shaded(Game *game, SDL_Rect inner,
                                  const char *name, Uint8 shade) {
    int idx = item_index_from_name(name);
    if (idx >= 0 && game->item_textures[idx]) {
        SDL_Texture *tex = game->item_textures[idx];
        int size = inner.w < inner.h ? inner.w : inner.h;
        SDL_Rect sq = {
            inner.x + (inner.w - size) / 2,
            inner.y + (inner.h - size) / 2,
            size,
            size
        };
        SDL_SetTextureColorMod(tex, shade, shade, shade);
        SDL_RenderCopy(game->renderer, tex, NULL, &sq);
        SDL_SetTextureColorMod(tex, 255, 255, 255);
    }
}

static void draw_item_icon_centered_shaded(Game *game, int cx, int cy,
                                           int size, const char *name,
                                           Uint8 shade) {
    int idx = item_index_from_name(name);
    if (idx >= 0 && game->item_textures[idx]) {
        SDL_Texture *tex = game->item_textures[idx];
        SDL_Rect sq = { cx - size / 2, cy - size / 2, size, size };
        SDL_SetTextureColorMod(tex, shade, shade, shade);
        SDL_RenderCopy(game->renderer, tex, NULL, &sq);
        SDL_SetTextureColorMod(tex, 255, 255, 255);
    }
}

static void draw_slot(Game *game, SDL_Rect r, const char *name, int amount,
                      Uint8 shade, bool hide_icon, bool draw_box) {
    SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);

    if (draw_box) {
        SDL_SetRenderDrawColor(game->renderer, 15, 15, 15, 200);
        SDL_RenderFillRect(game->renderer, &r);

        SDL_SetRenderDrawColor(game->renderer, 180, 180, 180, 255);
        SDL_RenderDrawRect(game->renderer, &r);

        SDL_Rect inner_b = { r.x + 2, r.y + 2, r.w - 4, r.h - 4 };
        SDL_SetRenderDrawColor(game->renderer, 60, 60, 60, 255);
        SDL_RenderDrawRect(game->renderer, &inner_b);
    }

    if (name && name[0] && !hide_icon) {
        int pad = 4;
        SDL_Rect inner = { r.x + pad, r.y + pad, r.w - 2 * pad, r.h - 2 * pad };
        draw_item_icon_shaded(game, inner, name, shade);
    }

    if (amount > 1) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%d", amount);
        SDL_Color c = { 255, 255, 255, 255 };
        text_draw_at(game->renderer, &game->text,
                     game->text.ui_path, FONT_SLOT_COUNT_SIZE,
                     buf, r.x + r.w - 16, r.y + r.h - 16, c);
    }
}

static void draw_table_item(Game *game, SDL_Rect cell, const char *name,
                            int amount, Uint8 shade) {
    int size = (int)(cell.w * TABLE_ICON_FACTOR);
    if (size < TABLE_ICON_MIN) size = TABLE_ICON_MIN;
    if (size > TABLE_ICON_MAX) size = TABLE_ICON_MAX;

    int cx = cell.x + cell.w / 2;
    int cy = cell.y + cell.h / 2;
    draw_item_icon_centered_shaded(game, cx, cy, size, name, shade);

    if (amount > 1) {
        char buf[16];
        snprintf(buf, sizeof(buf), "%d", amount);
        SDL_Color c = { 255, 255, 255, 255 };
        text_draw_at(game->renderer, &game->text,
                     game->text.ui_path, FONT_TABLE_COUNT_SIZE,
                     buf, cx + size / 2 - 10, cy + size / 2 - 14, c);
    }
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

/* ---------- Scene ---------- */
SceneType table_scene_run(Game *game) {
    static bool initialized = false;
    if (!initialized) {
        build_zones();
        init_table_items();
        initialized = true;
    }

    static bool was_in = false;
    if (!was_in) {
        drag_type = DRAG_NONE;
        drag_inv_idx = -1;
        drag_placed_idx = -1;
        mouse_was_down = false;
        back_btn_armed = false;
        was_in = true;
    }

    if (game->table_background)
        image_draw_fullscreen(game->renderer, game->table_background);
    else {
        SDL_SetRenderDrawColor(game->renderer, 30, 30, 30, 255);
        SDL_RenderClear(game->renderer);
    }

    SDL_Color ui_color = { 220, 220, 220, 255 };

    /* Mouse state (needed early for hover shading) */
    int mx = game_get_mouse_x(game);
    int my = game_get_mouse_y(game);
    Uint32 mbtn = SDL_GetMouseState(NULL, NULL);
    bool down = (mbtn & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;

    /* Placed items on the table */
    for (int i = 0; i < placed_count; i++) {
        if (drag_type == DRAG_GRID && i == drag_placed_idx) continue;
        SDL_Rect cell = zones[placed[i].zone].rect;
        Uint8 shade = SHADE_NORMAL;
        if (drag_type == DRAG_NONE && point_in_rect(mx, my, cell))
            shade = SHADE_HOVER;
        draw_table_item(game, cell, placed[i].item.name,
                        placed[i].item.amount, shade);
    }

    /* Inventory: one row of 5 slots, centered bottom */
    SDL_Rect box = inventory_box_rect();

    SDL_SetRenderDrawBlendMode(game->renderer, SDL_BLENDMODE_BLEND);

    SDL_SetRenderDrawColor(game->renderer, 100, 100, 100, 150);
    SDL_Rect sh = { box.x + 5, box.y + 5, box.w, box.h };
    SDL_RenderFillRect(game->renderer, &sh);

    SDL_SetRenderDrawColor(game->renderer, 0, 0, 0, 220);
    SDL_RenderFillRect(game->renderer, &box);

    SDL_SetRenderDrawColor(game->renderer, 120, 120, 120, 255);
    SDL_RenderDrawRect(game->renderer, &box);

    text_draw_at(game->renderer, &game->text,
                 game->text.ui_path, FONT_INV_LABEL_SIZE,
                 "Inventory:", box.x + 8, box.y - 22, ui_color);

    if (game->player) {
        for (int i = 0; i < INV_COLS; i++) {
            SDL_Rect r = inventory_slot_rect(i);
            bool dragging_this = (drag_type == DRAG_INV && i == drag_inv_idx);

            if (dragging_this) {
                /* source slot: empty frame */
                draw_slot(game, r, NULL, 0, SHADE_NORMAL, true, true);
            } else if (i < game->player->item_count) {
                Uint8 shade = SHADE_NORMAL;
                if (drag_type == DRAG_NONE && point_in_rect(mx, my, r))
                    shade = SHADE_HOVER;
                draw_slot(game, r,
                          game->player->items[i].name,
                          game->player->items[i].amount,
                          shade, false, true);
            } else {
                draw_slot(game, r, NULL, 0, SHADE_NORMAL, true, true);
            }
        }
    }

    /* Back button */
    bool over_back = point_in_rect(mx, my, back_button_rect());
    bool back_visual_pressed = back_btn_armed && over_back && down;
    draw_back_button(game, back_visual_pressed, ui_color);

    if (down && !mouse_was_down) {
        mouse_down_x = mx;
        mouse_down_y = my;
        bool consumed = false;

        /* 0) Back button press */
        if (over_back) {
            back_btn_armed = true;
            consumed = true;
        }

        /* 1) Click inventory slot -> start potential drag */
        if (!consumed && game->player) {
            for (int i = 0; i < game->player->item_count && i < INV_COLS; i++) {
                SDL_Rect r = inventory_slot_rect(i);
                if (point_in_rect(mx, my, r)) {
                    drag_type = DRAG_INV;
                    drag_inv_idx = i;
                    drag_off_x = mx - r.x;
                    drag_off_y = my - r.y;
                    consumed = true;
                    break;
                }
            }
        }

        /* 2) Click grid item -> start potential drag */
        if (!consumed) {
            for (int i = 0; i < placed_count; i++) {
                SDL_Rect r = zones[placed[i].zone].rect;
                if (point_in_rect(mx, my, r)) {
                    drag_type = DRAG_GRID;
                    drag_placed_idx = i;
                    drag_off_x = mx - r.x;
                    drag_off_y = my - r.y;
                    consumed = true;
                    break;
                }
            }
        }
    }

    /* Dragged item follows mouse (tinted dark) */
    if (drag_type == DRAG_INV && game->player &&
        drag_inv_idx >= 0 && drag_inv_idx < game->player->item_count) {
        SDL_Rect dr = { mx - drag_off_x, my - drag_off_y,
                        INV_SLOT_SIZE, INV_SLOT_SIZE };
        draw_slot(game, dr, game->player->items[drag_inv_idx].name,
                  game->player->items[drag_inv_idx].amount,
                  SHADE_DRAG, false, true);
    } else if (drag_type == DRAG_GRID && drag_placed_idx >= 0 &&
               drag_placed_idx < placed_count) {
        SDL_Rect cell = zones[placed[drag_placed_idx].zone].rect;
        SDL_Rect dr = { mx - drag_off_x, my - drag_off_y, cell.w, cell.h };
        draw_table_item(game, dr, placed[drag_placed_idx].item.name,
                        placed[drag_placed_idx].item.amount, SHADE_DRAG);
    }

    /* Release */
    if (!down && mouse_was_down) {
        if (back_btn_armed) {
            bool go_back = over_back;
            back_btn_armed = false;
            if (go_back) {
                drag_type = DRAG_NONE;
                drag_inv_idx = -1;
                drag_placed_idx = -1;
                was_in = false;
                return SCENE_CABIN;
            }
        }

        bool was_click = (abs(mx - mouse_down_x) < 8 &&
                          abs(my - mouse_down_y) < 8);

        if (drag_type == DRAG_GRID && drag_placed_idx >= 0 &&
            drag_placed_idx < placed_count) {

            SDL_Rect inv_box = inventory_box_rect();
            bool drop_on_inv = point_in_rect(mx, my, inv_box);

            if (was_click || drop_on_inv) {
                if (game->player &&
                    inv_can_add(game->player, placed[drag_placed_idx].item.name)) {
                    player_add_item(game->player,
                                    placed[drag_placed_idx].item.name,
                                    placed[drag_placed_idx].item.amount);
                    int old = placed[drag_placed_idx].zone;
                    zone_occupied[old] = false;
                    for (int j = drag_placed_idx; j < placed_count - 1; j++)
                        placed[j] = placed[j + 1];
                    placed_count--;
                }
            } else {
                int z = zone_at(mx, my);
                if (z < 0) z = find_nearest_zone(mx, my);

                if (z >= 0) {
                    int old = placed[drag_placed_idx].zone;
                    if (z != old) {
                        if (zone_occupied[z]) {
                            int pidx = placed_index_for_zone(z);
                            if (pidx >= 0) {
                                placed[drag_placed_idx].zone = z;
                                placed[pidx].zone = old;
                            }
                        } else {
                            zone_occupied[old] = false;
                            placed[drag_placed_idx].zone = z;
                            zone_occupied[z] = true;
                        }
                    }
                }
            }
        } else if (drag_type == DRAG_INV && game->player &&
                   drag_inv_idx >= 0 && drag_inv_idx < game->player->item_count) {

            if (was_click) {
                int z = find_first_free_zone();
                if (z >= 0 && placed_count < 32) {
                    placed[placed_count].item = game->player->items[drag_inv_idx];
                    placed[placed_count].item.amount = 1;
                    placed[placed_count].zone = z;
                    zone_occupied[z] = true;
                    placed_count++;

                    game->player->items[drag_inv_idx].amount--;
                    if (game->player->items[drag_inv_idx].amount <= 0) {
                        remove_inv_item(game->player, drag_inv_idx);
                    }
                }
            } else {
                int slot = inventory_slot_at(mx, my);
                if (slot >= 0) {
                    if (slot != drag_inv_idx &&
                        slot < game->player->item_count) {
                        Item tmp = game->player->items[slot];
                        game->player->items[slot] =
                            game->player->items[drag_inv_idx];
                        game->player->items[drag_inv_idx] = tmp;
                    }
                } else {
                    int z = zone_at(mx, my);
                    if (z < 0) z = find_nearest_zone(mx, my);

                    if (z >= 0 && placed_count < 32) {
                        if (zone_occupied[z]) {
                            int pidx = placed_index_for_zone(z);
                            if (pidx >= 0) {
                                Item dragged = game->player->items[drag_inv_idx];
                                Item tableItem = placed[pidx].item;

                                bool frees_slot = (dragged.amount == 1);
                                int future_count = game->player->item_count -
                                                   (frees_slot ? 1 : 0);
                                bool future_has = inv_has_name(game->player,
                                                               tableItem.name);

                                if (future_has || future_count < INV_COLS) {
                                    game->player->items[drag_inv_idx].amount--;
                                    if (game->player->items[drag_inv_idx].amount <= 0)
                                        remove_inv_item(game->player, drag_inv_idx);

                                    player_add_item(game->player,
                                                    tableItem.name,
                                                    tableItem.amount);

                                    strncpy(placed[pidx].item.name,
                                            dragged.name, 31);
                                    placed[pidx].item.name[31] = '\0';
                                    placed[pidx].item.amount = 1;
                                }
                            }
                        } else {
                            placed[placed_count].item =
                                game->player->items[drag_inv_idx];
                            placed[placed_count].item.amount = 1;
                            placed[placed_count].zone = z;
                            zone_occupied[z] = true;
                            placed_count++;

                            game->player->items[drag_inv_idx].amount--;
                            if (game->player->items[drag_inv_idx].amount <= 0) {
                                remove_inv_item(game->player, drag_inv_idx);
                            }
                        }
                    }
                }
            }
        }

        drag_type = DRAG_NONE;
        drag_inv_idx = -1;
        drag_placed_idx = -1;
    }

    mouse_was_down = down;

    const Uint8 *keys = SDL_GetKeyboardState(NULL);
    if (keys[SDL_SCANCODE_ESCAPE] || keys[SDL_SCANCODE_C]) {
        drag_type = DRAG_NONE;
        drag_inv_idx = -1;
        drag_placed_idx = -1;
        back_btn_armed = false;
        was_in = false;
        return SCENE_CABIN;
    }

    return SCENE_TABLE;
}
