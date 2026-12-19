CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -g $(shell sdl2-config --cflags)
LDFLAGS = $(shell sdl2-config --libs) -lSDL2_ttf -lSDL2_image
SRC = src/main.c src/text.c src/image.c src/patient.c src/scene_menu.c src/scene_cabin.c src/scene_table.c src/scene_patient.c src/player.c
OBJ = $(SRC:.c=.o)

medical_horror: $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) medical_horror
