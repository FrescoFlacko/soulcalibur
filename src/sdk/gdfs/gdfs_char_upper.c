/* @unit 8c22c0a4-8c22c5f4 @fill 00 @shc 5.1r08 -noextra */
typedef struct {
    int fad;
    int size;
    unsigned char flags;
    unsigned char hash;
    char name[34];
} GdfsDirEnt;
typedef struct {
    int num;
    int max;
    int fad;
    int pad;
    GdfsDirEnt ent[1];
} GdfsDirRec;
extern int gdFsReadWG(int, int, void *);

int gdfs_to_upper_char(int c)
{
    if ((signed char)c >= 'a' && (signed char)c <= 'z')
        c -= 32;
    return c;
}

void gdFsMemcpy(char *source, char *dest, int count)
{
    char *input = source;
    source = dest;
    while (count > 0) {
        *source = *input++;
        ++source;
        --count;
    }
}

int gdfs_name_equal_nocase(char *s1, char *s2, int n)
{
    while (n > 0) {
        if (*s1 != 0) {
            if ((char)gdfs_to_upper_char(*s1++) != (char)gdfs_to_upper_char(*s2++))
                return 0;
        } else {
            if (*s2 == 0)
                return 1;
            return 0;
        }
        n--;
    }
    return 1;
}

int gdfs_string_equal(const signed char *left, const signed char *right)
{
    signed char left_byte, right_byte;

    while ((left_byte = *left) != 0) {
        if ((left_byte = *left++) != (right_byte = *right++))
            return 0;
    }
    if ((right_byte = *right))
        return 0;
    return 1;
}

int gdfs_string_equal_nocase(char *s1, char *s2)
{
    while (*s1 != 0) {
        if ((char)gdfs_to_upper_char(*s1++) != (char)gdfs_to_upper_char(*s2++))
            return 0;
    }
    if (*s2)
        return 0;
    return 1;
}

int gdfs_component_length(char *text, char *set)
{
    int count = 0;
    for (; *text; text++, count++) {
        char *p = set;
        for (; *p; p++)
            if (*text == *p)
                return count;
    }
    return count;
}

int gdfs_name_hash(char *name)
{
    unsigned int h = 0xda;
    while (*name)
        h += (unsigned char)gdfs_to_upper_char(*name++);
    return (unsigned char)(h >> 2);
}

int gdfs_parse_dir_record(unsigned char *rec, GdfsDirEnt *ent)
{
    int len;
    if (rec[0] < 34)
        return 0;
    gdFsMemcpy((char *)rec + 2, (char *)&ent->fad, 4);
    gdFsMemcpy((char *)rec + 10, (char *)&ent->size, 4);
    ent->flags = rec[25];
    len = rec[32];
    if (!(ent->flags & 2))
        len -= 2;
    gdFsMemcpy((char *)rec + 33, ent->name, len);
    ent->name[len] = 0;
    if (ent->flags & 2) {
        if (ent->name[0] == 0) {
            ent->name[0] = '.';
        } else if (ent->name[0] == 1) {
            ent->name[0] = '.';
            ent->name[1] = '.';
            ent->name[2] = 0;
        }
    }
    ent->hash = gdfs_name_hash(ent->name);
    return rec[0];
}

int gdFsGetDirEnt(unsigned char *buf, int fad, GdfsDirRec *dir, int size)
{
    int count;
    int max;
    unsigned char *p;
    unsigned char *end;
    GdfsDirEnt *ent;
    int len;
    int err;
    ent = dir->ent;
    if (dir->fad == fad)
        return 0;
    count = 0;
    dir->fad = fad;
    max = dir->max;
    end = buf + 2048;
    while (size > 0) {
        err = gdFsReadWG(fad, 1, buf);
        if (err != 0) {
            dir->fad = 0;
            return err;
        }
        for (p = buf; count < max;) {
            if ((len = gdfs_parse_dir_record(p, ent)) == 0)
                break;
            if (count == 0 && ent->size != size)
                size = ent->size;
            p += len;
            ent++;
            count++;
            if (p >= end)
                break;
        }
        if (count >= max)
            break;
        size -= 2048;
        fad++;
    }
    dir->num = count;
    if (count != max || size == 0)
        return 0;
    if (size != 2048 || (p < end && *p != 0)) {
        dir->fad = 0;
        return -12;
    }
    return 0;
}

int gdFsSearchName(char *name, GdfsDirRec *dir, int mode)
{
    GdfsDirEnt *ent;
    int num;
    unsigned char hash;
    int i;
    num = dir->num;
    ent = dir->ent;
    hash = gdfs_name_hash(name);
    for (i = 0; i < num; i++, ent++) {
        if (ent->hash == hash) {
            if (mode == 1) {
                if (gdfs_string_equal((const signed char *)name, (const signed char *)ent->name) ==
                    1)
                    return i + 1;
            } else {
                if (gdfs_string_equal_nocase(name, ent->name) == 1)
                    return i + 1;
            }
        }
    }
    return 0;
}

typedef unsigned char Uint8;
typedef unsigned short Uint16;
typedef int Bool;
#define TRUE 1
#define FALSE 0
#define GDD_FS_SCTSIZE 2048
#define GDD_ERR_OK 0
extern int gdFsGetLE4(const Uint8 *);
extern char k_gdfs_path_separators[]; /* gdfs_path_separators */
struct path_record {
    Uint8 name_len;
    Uint8 ext_len; /* the extended attribute record's length */
    Uint8 extent[4]; /* the directory's first sector */
    Uint8 parent[2]; /* the parent's record number, from 1 */
    /* name_len bytes, with no NUL, and a pad byte after an odd name_len */
    char name[1];
};
/* the byte offset of struct path_record's name. SHC's side of the tree has
 * no stddef.h, and so no offsetof */
#define PT_NAME 8
/* the root directory's record number: the path table's first */
#define ROOT_RECORD 1

int gdFsSearchPath(Uint8 *buf, int fad, int size, const char *path)
{
    int parent;
    int no;
    int len;
    const char *name;
    Uint8 *pt;
    Uint8 *end;
    struct path_record *cur;
    struct path_record *rec;
    Uint16 rec_parent;
    int result;
    int step;
    int done;

    parent = ROOT_RECORD;
    done = 0;
    no = ROOT_RECORD;
    name = path + 1;
    pt = buf + GDD_FS_SCTSIZE;
    len = 0;
    cur = (struct path_record *)pt;
    end = (Uint8 *)cur;
    for (;;) {
        cur = (struct path_record *)pt;
        if (pt >= end || cur->name_len + (cur->name_len & 1) + PT_NAME + pt >= end) {
            step = buf + GDD_FS_SCTSIZE - pt;
            cur = (struct path_record *)(buf - step);
            gdFsMemcpy((char *)pt, (char *)cur, step);
            result = gdFsReadWG(fad, 1, buf);
            if (result != GDD_ERR_OK) {
                break;
            }
            pt = (Uint8 *)cur;
            fad++;
        }
        rec = cur;
        gdFsMemcpy((char *)rec->parent, (char *)&rec_parent, sizeof(rec_parent));
        if (rec_parent == parent &&
            (no == ROOT_RECORD ||
             (rec->name_len == len && gdfs_name_equal_nocase(rec->name, (char *)name, len)))) {
            name += len;
            parent = no;
            if (*name == '\0') {
                return gdFsGetLE4(rec->extent);
            }
            if (no != ROOT_RECORD) {
                name++;
            }
            len = gdfs_component_length((char *)name, k_gdfs_path_separators);
        }
        no++;
        done += step = rec->name_len + (rec->name_len & 1) + PT_NAME;
        pt += step;
        if (done >= size) {
            break;
        }
    }
    return 0;
}

int gdFsSearchPath_dds(Uint8 *buf, int fad, int size, const char *path, const char *first_name)
{
    int parent;
    int no;
    int done;
    int len;
    Bool first;
    int first_len;
    int want;
    const char *match;
    const char *s;
    const char *name;
    Uint8 *pt;
    Uint8 *end;
    struct path_record *cur;
    struct path_record *rec;
    Uint16 rec_parent;
    int step;
    int result;

    name = path;
    first = TRUE;
    first_len = 0;
    s = first_name;
    while (*s++ != '\0') {
        first_len++;
    }
    name++;
    parent = ROOT_RECORD;
    no = ROOT_RECORD;
    done = 0;
    pt = buf + GDD_FS_SCTSIZE;
    cur = (struct path_record *)pt;
    end = (Uint8 *)cur;
    len = 0;
    do {
        cur = (struct path_record *)pt;
        if (pt >= end || cur->name_len + (cur->name_len & 1) + PT_NAME + pt >= end) {
            step = buf + GDD_FS_SCTSIZE - pt;
            cur = (struct path_record *)(buf - step);
            gdFsMemcpy((char *)pt, (char *)cur, step);
            result = gdFsReadWG(fad, 1, buf);
            if (result != GDD_ERR_OK) {
                break;
            }
            pt = (Uint8 *)cur;
            fad++;
        }
        rec = cur;
        gdFsMemcpy((char *)rec->parent, (char *)&rec_parent, sizeof(rec_parent));
        if (rec_parent == parent) {
            if (no == ROOT_RECORD) {
                parent = no;
            } else {
                if (first == TRUE) {
                    want = first_len;
                    match = first_name;
                } else {
                    want = len;
                    match = name;
                }
                if (rec->name_len == want &&
                    gdfs_name_equal_nocase((char *)rec + PT_NAME, (char *)match, want)) {
                    if (!first) {
                        name += len;
                    }
                    if (*name == '\0') {
                        return gdFsGetLE4(rec->extent);
                    }
                    if (first == TRUE) {
                        for (;;) {
                            first = FALSE;
                            break;
                        }
                    } else if (no != ROOT_RECORD) {
                        name++;
                    }
                    len = gdfs_component_length((char *)name, k_gdfs_path_separators);
                    parent = no;
                }
            }
        }
        for (;;) {
            no++;
            break;
        }
        step = rec->name_len + (rec->name_len & 1) + PT_NAME, done += step;
        pt += step;
    } while (done < size);
    return 0;
}
