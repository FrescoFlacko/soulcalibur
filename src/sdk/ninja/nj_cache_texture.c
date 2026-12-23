/* @unit 8c244764-8c244850 @shc 5.1r08 -noextra */
typedef short Sint16;
typedef int Sint32;

typedef struct tag_cache {
    Sint16 magic;
    Sint16 used;
    Sint32 size;
    struct tag_cache *prev;
    struct tag_cache *next;
} CACHE;

extern CACHE _nj_cache_texture_head_;
extern CACHE *_nj_cache_texture_first_;

void njInitCacheTextureBuffer(CACHE *buf, Sint32 size)
{
    _nj_cache_texture_head_.size = 36;
    _nj_cache_texture_head_.magic = 0xa5;
    _nj_cache_texture_head_.used = 1;
    _nj_cache_texture_head_.next = buf;
    _nj_cache_texture_head_.prev = buf;
    buf->size = size;
    buf->magic = 0xa5;
    buf->used = 0;
    buf->prev = buf->next = &_nj_cache_texture_head_;
    _nj_cache_texture_first_ = _nj_cache_texture_head_.prev;
}

void *njCacheTextureMalloc(Sint32 bytes)
{
    CACHE *p, *q;
    Sint32 size;

    size = (bytes + 63) & ~31;
    for (p = _nj_cache_texture_head_.prev; p != &_nj_cache_texture_head_; p = p->prev) {
        if (!p->used && p->size >= size) {
            if (p->size - size > 64) {
                q = (CACHE *)((char *)p + size);
                q->size = p->size - size;
                q->magic = 0xa5;
                q->used = 0;
                p->prev->next = q;
                q->prev = p->prev;
                p->prev = q;
                q->next = p;
                p->size = size;
            }
            p->used = 1;
            return (char *)p + 32;
        }
    }
    return 0;
}

void njCacheTextureFree(void *buf)
{
    CACHE *p;

    p = (CACHE *)((char *)buf - 32);
    if (p->magic != 0xa5)
        return;
    if (!p->next->used) {
        p->prev->next = p->next;
        p->next->prev = p->prev;
        p->next->size += p->size;
        p = p->next;
    }
    if (!p->prev->used) {
        p->prev->prev->next = p;
        p->size += p->prev->size;
        p->prev = p->prev->prev;
    }
    p->used = 0;
}
