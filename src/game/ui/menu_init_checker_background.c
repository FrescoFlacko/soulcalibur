/* @unit 8c0f29c0-8c0f2d80 -round=zero -speed */
typedef struct {
    int unk_00;
    int unk_04;
    unsigned int format;
    char unk_0C[0x30 - 0x0C];
    int unk_30;
    char unk_34[0x40 - 0x34];
} TexEntry;

typedef struct {
    char unk_00[4];
    short unk_04;
    short unk_06;
    char unk_08[0x18 - 0x08];
    float speed_x;
    float speed_y;
    char unk_20[0x28 - 0x20];
    int color;
    char unk_2C[0x30 - 0x2C];
    TexEntry tex[224];
    unsigned char pix[16][16];
} ScrollPlane;

extern ScrollPlane g_scroll_plane;
extern char g_menu_checker_image_a[];
extern char g_menu_checker_image_b[];
extern void scroll_reset(void);
extern void palette_load(char *p, int a, int b, int c);
extern void texture_alloc_surface_at(TexEntry *t, int w, int h, int fmt, int addr);
extern void kmLoadTexture(TexEntry *t, char *data, int a, int b);

void menu_init_checker_background(int x, int y, int bank, int arg)
{
    int i, j;
    int n;
    int m;
    char *a, *b;

    scroll_reset();
    a = g_menu_checker_image_a;
    b = g_menu_checker_image_b;
    palette_load(a + 20, bank * 16, 16, 0);
    texture_alloc_surface_at(&g_scroll_plane.tex[150], 64, 64, 1280, 0);
    texture_alloc_surface_at(&g_scroll_plane.tex[151], 64, 64, 1280, 2048);
    kmLoadTexture(&g_scroll_plane.tex[150], a + 64, 0, 0);
    kmLoadTexture(&g_scroll_plane.tex[151], b + 64, 0, 0);
    g_scroll_plane.tex[150].unk_30 = 27;
    g_scroll_plane.tex[151].unk_30 = 27;
    n = 151;
    m = n - 1;
    for (i = 0; i < 16; i++) {
        for (j = 0; j < 16; j += 4) {
            if (i % 2 == 0) {
                *(g_scroll_plane.pix[i] + j + 0) = m;
                g_scroll_plane.pix[i][j + 1] = n;
                g_scroll_plane.pix[i][j + 2] = 255;
                g_scroll_plane.pix[i][j + 3] = 255;
            } else {
                *(g_scroll_plane.pix[i] + j + 0) = 255;
                g_scroll_plane.pix[i][j + 1] = 255;
                g_scroll_plane.pix[i][j + 2] = m;
                g_scroll_plane.pix[i][j + 3] = n;
            }
        }
    }
    g_scroll_plane.speed_x = 1.0f;
    g_scroll_plane.speed_y = -1.0f;
    g_scroll_plane.unk_04 = 1;
    g_scroll_plane.unk_06 = 2;
    g_scroll_plane.color = arg;
    g_scroll_plane.tex[150].format = (g_scroll_plane.tex[150].format & 0xF81FFFFF) + (bank << 21);
    g_scroll_plane.tex[151].format = (g_scroll_plane.tex[151].format & 0xF81FFFFF) + (bank << 21);
}
