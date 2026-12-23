/* @unit 8c034e00-8c034f40 -round=zero -speed */
#include "game/fighter.h"

extern int g_match_result;

int combat_get_finish_kind(Fighter *a, Fighter *b)
{
    int kind = -1;
    int move;

    if (g_match_result != 0) {
        if (b->round_wins == 0) {
            kind = 0;
            move = a->motion_id;
            switch (a->style) {
            case 6:
                switch (move) {
                case 287:
                case 234:
                    kind = 1;
                    break;
                }
                break;
            case 2:
                switch (move) {
                case 275:
                case 277:
                    kind = 2;
                    break;
                }
                break;
            case 14:
                switch (move) {
                case 284:
                case 266:
                    kind = 2;
                    break;
                case 268:
                    kind = 4;
                    break;
                }
                break;
            case 11:
                switch (move) {
                case 343:
                    kind = 2;
                    break;
                }
                break;
            case 5:
                switch (move) {
                case 103:
                    kind = 3;
                    break;
                }
                break;
            case 18:
                switch (move) {
                case 87:
                    kind = 3;
                    break;
                }
                break;
            }
        } else {
            kind = 5;
        }
    }
    return kind;
}
