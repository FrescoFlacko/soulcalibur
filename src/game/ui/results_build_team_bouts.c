/* @unit 8c0f6e40-8c0f7060 -round=zero -speed */
/* Results: the bouts of a team battle, in order, from the wins of both teams. */
typedef struct {
    int mode;
    int count;
    int cur;
    int picks[16][2];
    int winner[16];
    int result;
    char unk_D0[0x190 - 0xD0];
    float ratio;
} ResultsWork;

typedef struct {
    int fighter[2][8];
    int costume[2][8];
    char unk_80[0xC0 - 0x80];
    int count[2];
    char unk_C8[0xD0 - 0xC8];
    int beaten_by[2][8];
    char unk_110[0x150 - 0x110];
    float damage[2];
} TeamWork;

extern ResultsWork *g_results_work;
extern TeamWork g_battle_mode_work;

/* Works out the bouts of a team battle in order from who beat whom, for the results screen.
 *
 * members[] is the member of each team who fights next and beaten_by[] the opponent each member lost to. If both lost
 * to each other the bout was a draw and both teams send the next member; otherwise the loser's team does. The
 * battle ends when a team has no member left. ratio is the second side's share of all damage, or -1 if there was
 * none. */
void results_build_team_bouts(void)
{
    int members[2];
    int i;
    int lost_to[2];
    int team_size[2];
    int bout = 0;
    team_size[0] = g_battle_mode_work.count[0];
    team_size[1] = g_battle_mode_work.count[1];
    members[0] = 0;
    members[1] = bout;
    for (;;) {
        if (0) /* SHC regalloc barrier */
            g_results_work->ratio =
                g_battle_mode_work.damage[1] /
                (g_battle_mode_work.damage[0] + (*(g_battle_mode_work.damage + 1)));
        lost_to[0] = g_battle_mode_work.beaten_by[0][members[0]];
        lost_to[1] = g_battle_mode_work.beaten_by[1][members[1]];
        if ((lost_to[0] == members[1]) && (lost_to[1] == members[0])) {
            g_results_work->winner[bout] = -1;
            g_results_work->picks[bout][0] = members[0];
            g_results_work->picks[bout][1] = members[1];
            members[0]++;
            ++members[1];
            ++bout;
        } else {
            for (i = 0; i < 2;) {
                int other;
                other = 1 - i;
                if (lost_to[other] == members[i]) {
                    if (0) /* SHC regalloc barrier */
                        i = 0;
                    g_results_work->winner[bout] = i;
                    g_results_work->picks[bout][0] = members[0];
                    g_results_work->picks[bout][1] = members[1];
                    ++bout;
                    i = 2;
                    members[other]++;
                }
                i++;
            }
        }
        if ((members[0] >= team_size[0]) && (members[1] >= team_size[1])) {
            g_results_work->result = -1;
            break;
        }
        if (members[0] >= team_size[0]) {
            g_results_work->result = 1;
            break;
        }
        if (0) /* SHC regalloc barrier */
            i++;
        if (members[1] >= team_size[1]) {
            g_results_work->result = 0;
            break;
        }
    }
    if (0) /* SHC regalloc barrier */
        team_size[0] = g_battle_mode_work.count[0];
    g_results_work->count = bout;
    if (0) /* SHC regalloc barrier */
        g_results_work->result = -1;
    g_results_work->cur = 0;
    if ((g_battle_mode_work.damage[0] + g_battle_mode_work.damage[1]) == 0.0f)
        g_results_work->ratio = -1.0f;
    else
        g_results_work->ratio = g_battle_mode_work.damage[1] /
                                (g_battle_mode_work.damage[0] + (*(g_battle_mode_work.damage + 1)));
}
