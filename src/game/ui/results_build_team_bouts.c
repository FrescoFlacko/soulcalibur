/* @unit 8c0f6e40-8c0f7060 -round=zero -speed */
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

void results_build_team_bouts(void) {
    int idx[2];
    int i;
    int next[2];
    int num[2];
    int n = 0;
    num[0] = g_battle_mode_work.count[0];
    num[1] = g_battle_mode_work.count[1];
    idx[0] = 0;
    idx[1] = n;
    for (;;) {
        if (0) /* SHC regalloc barrier */ g_results_work->ratio = g_battle_mode_work.damage[1] / (g_battle_mode_work.damage[0] + (*(g_battle_mode_work.damage + 1)));
        next[0] = g_battle_mode_work.beaten_by[0][idx[0]];
        next[1] = g_battle_mode_work.beaten_by[1][idx[1]];
        if ((next[0] == idx[1]) && (next[1] == idx[0])) {
            g_results_work->winner[n] = -1;
            g_results_work->picks[n][0] = idx[0];
            g_results_work->picks[n][1] = idx[1];
            idx[0]++;
            ++idx[1];
            ++n;
        }
        else
        {
            for (i = 0; i < 2;) {
                int k;
                k = 1 - i;
                if (next[k] == idx[i]) {
        if (0) /* SHC regalloc barrier */ i = 0;
                    g_results_work->winner[n] = i;
                    g_results_work->picks[n][0] = idx[0];
                    g_results_work->picks[n][1] = idx[1];
                    ++n;
                    i = 2;
                    idx[k]++;
                }
                i++;
            }
        }
        if ((idx[0] >= num[0]) && (idx[1] >= num[1])) {
            g_results_work->result = -1;
            break;
        }
        if (idx[0] >= num[0]) {
            g_results_work->result = 1;
            break;
        }
        if (0) /* SHC regalloc barrier */ i++;
        if (idx[1] >= num[1]) {
            g_results_work->result = 0;
            break;
        }
    }
        if (0) /* SHC regalloc barrier */ num[0] = g_battle_mode_work.count[0];
    g_results_work->count = n;
        if (0) /* SHC regalloc barrier */ g_results_work->result = -1;
    g_results_work->cur = 0;
    if ((g_battle_mode_work.damage[0] + g_battle_mode_work.damage[1]) == 0.0f)
        g_results_work->ratio = -1.0f;
    else
        g_results_work->ratio = g_battle_mode_work.damage[1] / (g_battle_mode_work.damage[0] + (*(g_battle_mode_work.damage + 1)));
}
