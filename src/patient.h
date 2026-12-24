#ifndef PATIENT_H
#define PATIENT_H

#include <SDL2/SDL.h>
#include <stdbool.h>

#define MAX_NAME       32
#define MAX_DIALOGUE   256
#define MAX_MEDS       3
#define MAX_SYMPTOMS   4

#define MAX_SPRITES    3

typedef struct {
    char name[64];
    char image_file[64];
    SDL_Texture *image;
    char needed_meds[MAX_MEDS][32];
    int med_count;
} Disease;

typedef struct {
    char first_name[MAX_NAME];
    char last_name[MAX_NAME];
    char dialogue[MAX_DIALOGUE];
    char sprite_set[8];
    SDL_Texture *sprites[MAX_SPRITES];
    int current_sprite;
    Disease diseases[MAX_SYMPTOMS];
    int disease_count;
} Patient;

typedef struct PatientNode {
    Patient *patient;
    struct PatientNode *next;
} PatientNode;

typedef struct {
    PatientNode *head;
    int count;
} PatientQueue;

PatientQueue *queue_create(void);
void queue_destroy(PatientQueue *q);
void queue_enqueue(PatientQueue *q, Patient *p);
Patient *queue_peek(PatientQueue *q);

Patient *patient_generate(SDL_Renderer *renderer);
void patient_destroy(Patient *p);

#endif
