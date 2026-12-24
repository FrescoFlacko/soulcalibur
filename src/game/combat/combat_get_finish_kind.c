/* @unit 8c034e00-8c034f40 -round=zero -speed */
/* Finds out whether the last blow was one of the special finishes. */
#include "game/fighter.h"
#include "game/sc_gameplay_defs.h"

extern int g_match_result;

/* The moves that count as a special finish: motion ids of the style they are listed under. */
#define SOPHITIA_FINISH_1 287
#define SOPHITIA_FINISH_2 234
#define SEUNG_MINA_FINISH_1 275
#define SEUNG_MINA_FINISH_2 277
#define LIZARDMAN_FINISH_1 284
#define LIZARDMAN_FINISH_2 266
#define LIZARDMAN_FINISH_3 268
#define IVY_FINISH 343
#define VOLDO_FINISH 103
#define ASTAROTH_FINISH 87
#define FINISH_ROUND_LOST 5

/* Tells which kind of finish the last blow was. -1: the round is still open; 5: the loser had won a round; 0: an
 * ordinary win without losing a round; 1 to 4: such a win with one of the moves listed for that style. The number also
 * picks the camera shot of the winner. */
int combat_get_finish_kind(Fighter *winner, Fighter *loser)
{
    int kind = -1;
    int move;

    if (g_match_result != SC_RESULT_NONE) {
        if (loser->round_wins == 0) {
            kind = 0;
            move = winner->motion_id;
            switch (winner->style) {
            case SC_CHAR_SOPHITIA:
                switch (move) {
                case SOPHITIA_FINISH_1:
                case SOPHITIA_FINISH_2:
                    kind = 1;
                    break;
                }
                break;
            case SC_CHAR_SEUNG_MINA:
                switch (move) {
                case SEUNG_MINA_FINISH_1:
                case SEUNG_MINA_FINISH_2:
                    kind = 2;
                    break;
                }
                break;
            case SC_CHAR_LIZARDMAN:
                switch (move) {
                case LIZARDMAN_FINISH_1:
                case LIZARDMAN_FINISH_2:
                    kind = 2;
                    break;
                case LIZARDMAN_FINISH_3:
                    kind = 4;
                    break;
                }
                break;
            case SC_CHAR_IVY:
                switch (move) {
                case IVY_FINISH:
                    kind = 2;
                    break;
                }
                break;
            case SC_CHAR_VOLDO:
                switch (move) {
                case VOLDO_FINISH:
                    kind = 3;
                    break;
                }
                break;
            case SC_CHAR_ASTAROTH:
                switch (move) {
                case ASTAROTH_FINISH:
                    kind = 3;
                    break;
                }
                break;
            }
        } else {
            kind = FINISH_ROUND_LOST;
        }
    }
    return kind;
}
