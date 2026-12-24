/* @unit 8c0a6000-8c0a6080 -round=zero -speed */
/* Loads the expression scripts all characters share. */

#define ABS(x) ((x) < 0 ? -(x) : (x))

/* A negative size marks a chunk that is present but not to be used. */
typedef struct {
    int id, size;
} Chunk;
typedef struct {
    int unk_00[2];
    int offset;
    int unk_0C;
    Chunk chunk[3];
} ChunkFile;

extern void lz_decompress(void *source, void *target);
extern char g_face_common_scripts[], g_face_common_shapes[];
extern int g_face_common_flags;

#define CHUNK_WORDS 3
#define FACE_COMMON_LOADED 3

void face_load_common_scripts(ChunkFile *file)
{
    Chunk *chunk = (Chunk *)file;
    char *source = (char *)file;

    source += ((ChunkFile *)chunk)->offset;
    chunk += CHUNK_WORDS; /* file->chunk[1] */
    if (chunk->size > 0)
        lz_decompress(source, g_face_common_scripts);
    source += ABS(chunk->size);
    chunk++;
    if (chunk->size > 0)
        lz_decompress(source, g_face_common_shapes);
    g_face_common_flags = FACE_COMMON_LOADED;
}
