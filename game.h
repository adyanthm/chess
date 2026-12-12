#ifndef GAME_H
#define GAME_H
#include <raylib.h>
#include "engine.h"

void load_pieces(void);
void unload_pieces(void);
void game_frame(void);
void start_local(void);
void start_online(Side side);

#endif
