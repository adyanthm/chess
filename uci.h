#ifndef UCI_H
#define UCI_H
#include "engine.h"

void move_to_uci(MoveEntry h, char out[6]);
bool uci_to_move(const char *s, Move *out);   // was missing

#endif
