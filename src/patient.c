#define _POSIX_C_SOURCE 200809L
#include "patient.h"
#include "image.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define MAX_SYMPTOM_DEFS 16
#define MAX_PATIENT_TEMPLATES 16

typedef struct {
    char key[8];
    char name[64];
    char image_file[64];
    char medicine[32];
} SymptomDef;

typedef struct {
    char first_name[MAX_NAME];
    char last_name[MAX_NAME];
    char dialogue[MAX_DIALOGUE];
    char sprite_files[MAX_SPRITES][64];
    char symptom_keys[MAX_SYMPTOMS][8];
    int symptom_count;
} PatientTemplate;

static SymptomDef   g_symptoms[MAX_SYMPTOM_DEFS];
static int          g_symptom_count = 0;
static PatientTemplate g_templates[MAX_PATIENT_TEMPLATES];
static int          g_template_count = 0;
static bool         g_data_loaded = false;

/* ---------- string helpers ---------- */
static void trim(char *s) {
    char *p = s;
    while (*p && isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
}

static void strip_comment(char *s) {
    char *p = strchr(s, '#');
    if (p) *p = '\0';
}

static bool parse_quoted(const char *s, char *out, int out_size) {
    const char *q1 = strchr(s, '"');
    if (!q1) return false;
    const char *q2 = strchr(q1 + 1, '"');
    if (!q2) return false;
    int len = (int)(q2 - q1 - 1);
    if (len >= out_size) len = out_size - 1;
    memcpy(out, q1 + 1, len);
    out[len] = '\0';
    return true;
}

static int parse_list_strings(const char *s, char out[][64], int max) {
    const char *p = strchr(s, '[');
    if (!p) return 0;
    p++;
    int count = 0;
    while (*p && *p != ']' && count < max) {
        while (*p && (*p == ' ' || *p == ',' || *p == '\t')) p++;
        if (*p == '"') {
            p++;
            const char *start = p;
            while (*p && *p != '"') p++;
            int len = (int)(p - start);
            if (len >= 64) len = 63;
            memcpy(out[count], start, len);
            out[count][len] = '\0';
            count++;
            if (*p == '"') p++;
        } else {
            break;
        }
    }
    return count;
}

static int parse_list_tokens(const char *s, char out[][8], int max) {
    const char *p = strchr(s, '[');
    if (!p) return 0;
    p++;
    int count = 0;
    while (*p && *p != ']' && count < max) {
        while (*p && (*p == ' ' || *p == ',' || *p == '\t')) p++;
        if (!*p || *p == ']') break;
        const char *start = p;
        while (*p && *p != ',' && *p != ' ' && *p != ']' && *p != '\t') p++;
        int len = (int)(p - start);
        if (len >= 8) len = 7;
        memcpy(out[count], start, len);
        out[count][len] = '\0';
        count++;
    }
    return count;
}

/* ---------- texture loading with fallback ---------- */
static SDL_Texture *load_tex_fallback(SDL_Renderer *r, const char *prefix,
                                      const char *file) {
    if (!file || !file[0]) return NULL;
    char path[256];
    if (prefix && prefix[0]) {
        snprintf(path, sizeof(path), "%s%s", prefix, file);
        SDL_Texture *t = image_load(r, path);
        if (t) return t;
    }
    snprintf(path, sizeof(path), "assets/%s", file);
    SDL_Texture *t = image_load(r, path);
    if (t) return t;
    return image_load(r, file);
}

static SymptomDef *find_symptom(const char *key) {
    for (int i = 0; i < g_symptom_count; i++) {
        if (strcmp(g_symptoms[i].key, key) == 0) return &g_symptoms[i];
    }
    return NULL;
}

/* ---------- parser ---------- */
static bool load_data(void) {
    if (g_data_loaded) return g_template_count > 0;

    const char *paths[] = { "assets/patients.txt", "patients.txt", NULL };
    FILE *f = NULL;
    for (int i = 0; paths[i]; i++) {
        f = fopen(paths[i], "r");
        if (f) break;
    }
    if (!f) {
        fprintf(stderr, "Could not open patients data file (assets/patients.txt)\n");
        g_data_loaded = true;
        return false;
    }

    int section = 0;      /* 0 none, 1 symptoms, 2 patients */
    int in_block = 0;     /* 0 none, 1 symptom, 2 patient */
    SymptomDef *cur_sym = NULL;
    PatientTemplate *cur_pat = NULL;

    char line[512];
    while (fgets(line, sizeof(line), f)) {
        strip_comment(line);
        trim(line);
        if (!line[0]) continue;

        if (strcmp(line, "symptoms {") == 0) { section = 1; continue; }
        if (strcmp(line, "patients {") == 0) { section = 2; continue; }

        if (line[0] == '}') {
            in_block = 0;
            cur_sym = NULL;
            cur_pat = NULL;
            continue;
        }

        /* block start: key { */
        char *brace = strchr(line, '{');
        if (brace && !strchr(line, ':')) {
            *brace = '\0';
            trim(line);
            if (section == 1) {
                if (g_symptom_count < MAX_SYMPTOM_DEFS) {
                    cur_sym = &g_symptoms[g_symptom_count++];
                    memset(cur_sym, 0, sizeof(*cur_sym));
                    strncpy(cur_sym->key, line, 7);
                }
                in_block = 1;
            } else if (section == 2) {
                if (g_template_count < MAX_PATIENT_TEMPLATES) {
                    cur_pat = &g_templates[g_template_count++];
                    memset(cur_pat, 0, sizeof(*cur_pat));
                }
                in_block = 2;
            }
            continue;
        }

        /* field: value */
        char *colon = strchr(line, ':');
        if (!colon) continue;
        *colon = '\0';
        char *field = line;
        char *value = colon + 1;
        trim(field);
        trim(value);

        if (in_block == 1 && cur_sym) {
            if (strcmp(field, "name") == 0) {
                parse_quoted(value, cur_sym->name, sizeof(cur_sym->name));
            } else if (strcmp(field, "image") == 0) {
                parse_quoted(value, cur_sym->image_file, sizeof(cur_sym->image_file));
            } else if (strcmp(field, "medicine") == 0) {
                parse_quoted(value, cur_sym->medicine, sizeof(cur_sym->medicine));
            }
        } else if (in_block == 2 && cur_pat) {
            if (strcmp(field, "first_name") == 0) {
                parse_quoted(value, cur_pat->first_name, sizeof(cur_pat->first_name));
            } else if (strcmp(field, "last_name") == 0) {
                parse_quoted(value, cur_pat->last_name, sizeof(cur_pat->last_name));
            } else if (strcmp(field, "dialogue") == 0) {
                parse_quoted(value, cur_pat->dialogue, sizeof(cur_pat->dialogue));
            } else if (strcmp(field, "sprites") == 0) {
                parse_list_strings(value, cur_pat->sprite_files, MAX_SPRITES);
            } else if (strcmp(field, "symptoms") == 0) {
                cur_pat->symptom_count =
                    parse_list_tokens(value, cur_pat->symptom_keys, MAX_SYMPTOMS);
            }
        }
    }

    fclose(f);
    g_data_loaded = true;
    return g_template_count > 0;
}

/* ---------- patient creation ---------- */
static Patient *create_patient_from_template(const PatientTemplate *tmpl,
                                             SDL_Renderer *renderer) {
    Patient *p = calloc(1, sizeof(Patient));
    if (!p) return NULL;

    strncpy(p->first_name, tmpl->first_name, MAX_NAME - 1);
    strncpy(p->last_name,  tmpl->last_name,  MAX_NAME - 1);
    strncpy(p->dialogue,   tmpl->dialogue,   MAX_DIALOGUE - 1);
    p->current_sprite = 0;

    for (int i = 0; i < MAX_SPRITES; i++) {
        if (tmpl->sprite_files[i][0]) {
            p->sprites[i] = load_tex_fallback(renderer, "assets/NPCS/Sprites/",
                                              tmpl->sprite_files[i]);
        }
    }

    p->disease_count = 0;
    for (int s = 0; s < tmpl->symptom_count; s++) {
        SymptomDef *sd = find_symptom(tmpl->symptom_keys[s]);
        if (!sd || p->disease_count >= MAX_SYMPTOMS) continue;

        Disease *d = &p->diseases[p->disease_count];
        strncpy(d->name, sd->name, sizeof(d->name) - 1);
        strncpy(d->image_file, sd->image_file, sizeof(d->image_file) - 1);
        d->image = load_tex_fallback(renderer, "assets/meds/", sd->image_file);
        strncpy(d->needed_meds[0], sd->medicine, sizeof(d->needed_meds[0]) - 1);
        d->med_count = 1;
        p->disease_count++;
    }

    return p;
}

Patient *patient_generate(SDL_Renderer *renderer) {
    if (!load_data()) return NULL;
    if (g_template_count == 0) return NULL;
    int idx = rand() % g_template_count;
    return create_patient_from_template(&g_templates[idx], renderer);
}

void patient_destroy(Patient *p) {
    if (!p) return;
    for (int i = 0; i < MAX_SPRITES; i++) {
        if (p->sprites[i]) SDL_DestroyTexture(p->sprites[i]);
    }
    for (int i = 0; i < p->disease_count; i++) {
        if (p->diseases[i].image) SDL_DestroyTexture(p->diseases[i].image);
    }
    free(p);
}

/* ---------- queue ---------- */
PatientQueue *queue_create(void) {
    return calloc(1, sizeof(PatientQueue));
}

void queue_destroy(PatientQueue *q) {
    if (!q) return;
    PatientNode *n = q->head;
    while (n) {
        PatientNode *next = n->next;
        patient_destroy(n->patient);
        free(n);
        n = next;
    }
    free(q);
}

void queue_enqueue(PatientQueue *q, Patient *p) {
    if (!q || !p) return;
    PatientNode *node = calloc(1, sizeof(PatientNode));
    if (!node) return;
    node->patient = p;
    node->next = NULL;
    if (!q->head) {
        q->head = node;
    } else {
        PatientNode *cur = q->head;
        while (cur->next) cur = cur->next;
        cur->next = node;
    }
    q->count++;
}

Patient *queue_peek(PatientQueue *q) {
    if (!q || !q->head) return NULL;
    return q->head->patient;
}
