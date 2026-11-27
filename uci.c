#include "engine.h"
#include "uci.h"
#include <string.h>


// Lookup table: piece type (2-5) -> UCI promotion letter.
// Uses designated initializers, so unlisted indices (0, 1) are zero-filled.
// Index with TYPE_OF(piece) only (no color bit), or you read out of bounds.
static const char promo_char[] = {[W_QUEEN] = 'q', [W_ROOK] = 'r', [W_BISHOP] = 'b', [W_KNIGHT] = 'n'};

// Convert a recorded move into a UCI string like "e2e4" or "e7e8q".
// out must hold 6 bytes: 4 for squares, 1 for optional promotion, 1 for '\0'.
void move_to_uci(MoveEntry h, char out[6]) {
    out[0] = 'a' + FILE_OF(h.move.from);
    out[1] = '8' - RANK_OF(h.move.from);
    out[2] = 'a' + FILE_OF(h.move.to);
    out[3] = '8' - RANK_OF(h.move.to);
    if (h.promo) { out[4] = promo_char[h.promo]; out[5] = 0; }
    else         { out[4] = 0; }
}

// Convert two UCI characters (e.g. "e2") into a square index 0-63.
// Returns -1 if the text isn't a valid square.
static int parse_sq(const char *s) {
    if (s[0] < 'a' || s[0] > 'h' || s[1] < '1' || s[1] > '8') return -1;
    return SQ(s[0] - 'a', '8' - s[1]);
}

/*
 * Parse a UCI move string (e.g. "e2e4", "e7e8q") into a `Move` for the
 * CURRENT position in `game`. Returns false if the move is invalid.
 */

bool uci_to_move(const char *s, Move *out) {
    if (strlen(s) < 4) return false;
    int from = parse_sq(s), to = parse_sq(s + 2);
    if (from < 0 || to < 0) return false;

    uint8_t piece = game.board[from];
    if (piece == EMPTY) return false;   // avoid empty moves.

    if (is_promotion_move(from, to)) {
        switch (s[4]) {
            case 'q': piece = W_QUEEN  | (piece & COLOR_BIT); break;
            case 'r': piece = W_ROOK   | (piece & COLOR_BIT); break;
            case 'b': piece = W_BISHOP | (piece & COLOR_BIT); break;
            case 'n': piece = W_KNIGHT | (piece & COLOR_BIT); break;
            default:  return false;
        }
    }
    *out = (Move){ .from = from, .to = to, .piece = piece };
    return true;
}
