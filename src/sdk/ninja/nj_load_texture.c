/* @unit 8c241e20-8c243564 @shc 5.1r08 -noextra */
typedef signed char Sint8;
typedef signed short Sint16;
typedef unsigned short Uint16;
typedef int Sint32;
typedef unsigned int Uint32;

typedef struct {
    Uint32 Type;
    Uint32 BitDepth;
    Uint32 PixelFormat;
    Uint32 nWidth;
    Uint32 nHeight;
    Uint32 TextureSize;
    Uint32 fSurfaceFlags;
    Uint32 *pSurface;
    Uint32 *pVirtual;
    Uint32 *pPhysical;
} NJS_TEXSURFACE;

typedef struct {
    void *texaddr;
    NJS_TEXSURFACE texsurface;
} NJS_TEXINFO;

typedef struct {
    Uint32 globalIndex;
    Uint32 bank;
    Uint32 tspparambuffer;
    Uint32 texparambuffer;
    Uint32 texflag;
    NJS_TEXINFO texinfo;
    Sint16 count;
    Sint16 dummy;
} NJS_TEXMEMLIST;

typedef struct {
    void *filename;
    Uint32 attr;
    Uint32 texaddr;
} NJS_TEXNAME;

typedef struct {
    NJS_TEXNAME *textures;
    Uint32 nbTexture;
} NJS_TEXLIST;

typedef struct {
    Sint32 n;
    Sint32 globalIndex;
    Sint32 texerr;
    Sint32 gderr;
    Sint32 gdstat;
} NJS_TEXERRSTAT;

extern NJS_TEXERRSTAT _nj_texerr_;
extern NJS_TEXMEMLIST *_nj_texmemlist;
extern Uint32 _nj_texmemsize;
extern Uint32 _nj_user_globalIndex;
extern Sint32 njLoadTexMemFromMemory(NJS_TEXNAME *name, NJS_TEXINFO *info);
extern NJS_TEXSURFACE _nj_tex_err_surface;
extern NJS_TEXINFO *_nj_load_texinfo_ptr_;
extern NJS_TEXINFO _nj_load_texinfo_work_;
extern Sint32 (*_njloadtexture[])();
extern Sint32 njSearchTexList(NJS_TEXMEMLIST *list, Uint32 size, Uint32 globalIndex);
extern Sint32 njSearchTexList3(NJS_TEXMEMLIST *list, Uint32 size, Uint32 globalIndex, Uint32 bank);
extern void njEntryTexMemList(NJS_TEXMEMLIST **addr, NJS_TEXINFO *info, Uint32 globalIndex,
                              Uint32 flag, Sint32 bank);
extern void njSetTextureParam(NJS_TEXMEMLIST *list);
extern void njSetPaletteBankLN(NJS_TEXMEMLIST *list, Uint32 bank);
extern Sint32 njCheckFileName(Sint8 *name, void *filename);
extern Sint32 njTexFopen(Sint8 *name);
extern void njTexFclose(void);
extern void njMemCopy(void *dst, void *src, Uint32 size);
extern Uint32 njGetFileGlobalIndex(NJS_TEXNAME *name);
extern Sint32 njGetFileTexType(void);
extern Sint32 njCheckPaletteType(Uint32 type);
extern Sint32 njLoadCacheFromFile(NJS_TEXNAME *name, NJS_TEXINFO *info);
extern Sint32 njLoadTexMemFromFile(NJS_TEXNAME *name, NJS_TEXINFO *info);
extern Sint32 njLoadTexMemFromCache(NJS_TEXNAME *name, NJS_TEXINFO *info);
extern void njSetFlagAddrAllTexture(Uint32 globalIndex, Uint32 flag, void *addr);
extern NJS_TEXINFO *njTexMemList(Uint32 globalIndex);
extern Sint32 njTexDownloadCache(Sint32 mode, NJS_TEXINFO *info);

Sint32 njLoadTextureLN(NJS_TEXLIST *texlist, Uint32 n)
{
    Sint32 mode = 0;

    if (texlist->textures[n].attr & 0x40000000)
        mode = 1;
    return _njloadtexture[mode](texlist, n);
}

Sint32 njLoadFileTexture(NJS_TEXLIST *texlist, Uint32 n)
{
    NJS_TEXMEMLIST **tm;
    NJS_TEXMEMLIST **ptm;
    NJS_TEXMEMLIST *mlist;
    NJS_TEXNAME *tn;
    NJS_TEXNAME *prev;
    Sint32 unused_stack;
    Sint32 err;
    Sint8 name[256];
    Sint32 idx, idx2;
    Sint32 pal;
    Uint32 globalIndex;
    Uint32 bank;
    Sint32 mode;
    Sint32 type;
    Uint32 flag;
    Uint32 i;

    pal = 0;
    bank = -1;
    tn = &texlist->textures[n];
    tm = (NJS_TEXMEMLIST **)&tn->texaddr;
    if (tn->attr & 0x10000) {
        if (n > 0) {
            prev = &texlist->textures[n - 1];
            ptm = (NJS_TEXMEMLIST **)&prev->texaddr;
            bank = (tn->texaddr & 0xfc000000) >> 26;
            idx = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
            if (_nj_texmemlist[idx].texflag & 1)
                njEntryTexMemList(tm, &(*ptm)->texinfo, globalIndex, 3, bank);
            else
                njEntryTexMemList(tm, &(*ptm)->texinfo, globalIndex, 2, bank);
            (*tm)->dummy = 0;
            njSetTextureParam(*tm);
            njSetPaletteBankLN(*tm, bank);
            pal = 1;
            return 1;
        }
    }
    if ((err = njCheckFileName(name, tn->filename)) > 0) {
        if (texlist->textures[n].attr & 0x800000) {
            globalIndex = texlist->textures[n].texaddr;
            idx = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
            if (idx < 0)
                mode = 2;
            else
                mode = 1;
            if ((err = njTexFopen(name)) < 0) {
                njMemCopy(&_nj_load_texinfo_work_.texsurface, &_nj_tex_err_surface, 40);
                njEntryTexMemList(tm, &_nj_load_texinfo_work_, globalIndex, 0, -1);
                (*tm)->dummy = -err;
                (*tm)->count = 0;
                return -1;
            }
        } else if (texlist->textures[n].attr & 0x1000000) {
            globalIndex = texlist->textures[n].texaddr & 0x3ffffff;
            bank = (tn->texaddr & 0xfc000000) >> 26;
            idx = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
            if (idx < 0) {
                mode = 2;
            } else {
                idx2 = njSearchTexList3(_nj_texmemlist, _nj_texmemsize, globalIndex, bank);
                if (idx2 < 0)
                    mode = 0;
                else
                    mode = 1;
            }
            pal = 1;
            if ((err = njTexFopen(name)) < 0) {
                njMemCopy(&_nj_load_texinfo_work_.texsurface, &_nj_tex_err_surface, 40);
                njEntryTexMemList(tm, &_nj_load_texinfo_work_, globalIndex, 0, bank);
                (*tm)->dummy = -err;
                (*tm)->count = 0;
                return -1;
            }
        } else {
            if ((err = njTexFopen(name)) < 0) {
                njMemCopy(&_nj_load_texinfo_work_.texsurface, &_nj_tex_err_surface, 40);
                njEntryTexMemList(tm, &_nj_load_texinfo_work_, globalIndex, 0, -1);
                (*tm)->dummy = -err;
                (*tm)->count = 0;
                return -1;
            }
            globalIndex = njGetFileGlobalIndex(tn);
            type = njGetFileTexType();
            if (type == -1) {
                njMemCopy(&_nj_load_texinfo_work_.texsurface, &_nj_tex_err_surface, 40);
                njEntryTexMemList(tm, &_nj_load_texinfo_work_, globalIndex, 0, -1);
                _nj_texerr_.texerr = 1;
                njTexFclose();
                return -1;
            }
            pal = njCheckPaletteType(type & 0xff00);
            if (pal == 1) {
                bank = (tn->texaddr & 0xfc000000) >> 26;
                idx = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
                if (idx < 0) {
                    mode = 2;
                } else {
                    idx2 = njSearchTexList3(_nj_texmemlist, _nj_texmemsize, globalIndex, bank);
                    if (idx2 < 0)
                        mode = 0;
                    else
                        mode = 1;
                }
            } else {
                if (globalIndex == -1) {
                    njEntryTexMemList(tm, &_nj_load_texinfo_work_, globalIndex, 0, -1);
                    (*tm)->dummy = 9;
                    (*tm)->count = 0;
                    njTexFclose();
                    _nj_texerr_.texerr = 9;
                    return -1;
                }
                idx = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
                if (idx < 0)
                    mode = 2;
                else
                    mode = 1;
            }
        }
        switch (mode) {
        case 0:
            mlist = &_nj_texmemlist[idx];
            flag = mlist->texflag;
            if (flag & 2) {
                switch (tn->attr & 0xa0000000) {
                case 0:
                    njEntryTexMemList(tm, &mlist->texinfo, globalIndex, 2, bank);
                    (*tm)->dummy = 0;
                    (*tm)->count = 1;
                    njSetTextureParam(*tm);
                    njSetPaletteBankLN(*tm, bank);
                    break;
                case 0x80000000:
                case 0x20000000:
                    if (!(mlist->texflag & 1)) {
                        if ((err = njLoadCacheFromFile(tn, &(*tm)->texinfo)) < 0) {
                            (*tm)->dummy = -err;
                            _nj_texerr_.n = n;
                            _nj_texerr_.globalIndex = globalIndex;
                            njTexFclose();
                            return -1;
                        } else {
                            njEntryTexMemList(tm, &mlist->texinfo, globalIndex, 2, bank);
                            (*tm)->dummy = 0;
                            (*tm)->count = 1;
                            njSetTextureParam(*tm);
                            njSetPaletteBankLN(*tm, bank);
                            for (i = 0; i < _nj_texmemsize; i++) {
                                if (_nj_texmemlist[i].globalIndex == globalIndex) {
                                    _nj_texmemlist[i].texflag |= 1;
                                    _nj_texmemlist[i].texinfo.texaddr = (*tm)->texinfo.texaddr;
                                }
                            }
                        }
                    } else {
                        njEntryTexMemList(tm, &mlist->texinfo, globalIndex, 3, bank);
                        (*tm)->dummy = 0;
                        (*tm)->count = 1;
                        njSetTextureParam(*tm);
                        njSetPaletteBankLN(*tm, bank);
                    }
                    break;
                }
            } else {
                switch (tn->attr & 0xa0000000) {
                case 0:
                    if ((err = njLoadTexMemFromCache(tn, &mlist->texinfo)) < 0) {
                        (*tm)->dummy = -err;
                        _nj_texerr_.n = n;
                        _nj_texerr_.globalIndex = globalIndex;
                        njTexFclose();
                        return -1;
                    } else {
                        njEntryTexMemList(tm, &mlist->texinfo, globalIndex, 1, bank);
                        (*tm)->dummy = 0;
                        njSetFlagAddrAllTexture(globalIndex, 2, (*tm)->texinfo.texaddr);
                    }
                    break;
                case 0x80000000:
                    njEntryTexMemList(tm, &mlist->texinfo, globalIndex, 1, bank);
                    break;
                case 0x20000000:
                    if ((err = njLoadTexMemFromCache(tn, &mlist->texinfo)) < 0) {
                        (*tm)->dummy = -err;
                        _nj_texerr_.n = n;
                        _nj_texerr_.globalIndex = globalIndex;
                        njTexFclose();
                        return -1;
                    } else {
                        njEntryTexMemList(tm, &mlist->texinfo, globalIndex, 1, bank);
                        (*tm)->dummy = 0;
                        njSetFlagAddrAllTexture(globalIndex, 2, (*tm)->texinfo.texaddr);
                    }
                    break;
                }
            }
            return 1;
        case 1:
            *tm = &_nj_texmemlist[idx];
            switch (tn->attr & 0xa0000000) {
            case 0:
                if ((*tm)->texflag & 2) {
                    (*tm)->count++;
                } else {
                    if ((err = njLoadTexMemFromCache(tn, &_nj_texmemlist[idx].texinfo)) < 0) {
                        (*tm)->dummy = -err;
                        _nj_texerr_.n = n;
                        _nj_texerr_.globalIndex = globalIndex;
                        njTexFclose();
                        return -1;
                    } else {
                        (*tm)->dummy = 0;
                        (*tm)->texflag |= 2;
                        (*tm)->count++;
                        if (pal)
                            njSetFlagAddrAllTexture(globalIndex, 2, (*tm)->texinfo.texaddr);
                    }
                }
                break;
            case 0x80000000:
                if (!((*tm)->texflag & 1)) {
                    if ((err = njLoadCacheFromFile(tn, &(*tm)->texinfo)) < 0) {
                        (*tm)->dummy = -err;
                        _nj_texerr_.n = n;
                        _nj_texerr_.globalIndex = globalIndex;
                        njTexFclose();
                        return -1;
                    } else {
                        (*tm)->dummy = 0;
                        (*tm)->texflag |= 1;
                    }
                }
                break;
            case 0x20000000:
                if ((*tm)->texflag & 2) {
                    (*tm)->count++;
                    if (!((*tm)->texflag & 1)) {
                        if ((err = njLoadCacheFromFile(tn, &(*tm)->texinfo)) < 0) {
                            (*tm)->dummy = -err;
                            _nj_texerr_.n = n;
                            _nj_texerr_.globalIndex = globalIndex;
                            njTexFclose();
                            return -1;
                        } else {
                            (*tm)->dummy = 0;
                            (*tm)->texflag |= 1;
                        }
                    }
                } else {
                    if ((err = njLoadTexMemFromCache(tn, &(*tm)->texinfo)) < 0) {
                        (*tm)->dummy = -err;
                        _nj_texerr_.n = n;
                        _nj_texerr_.globalIndex = globalIndex;
                        njTexFclose();
                        return -1;
                    } else {
                        (*tm)->dummy = 0;
                        (*tm)->texflag |= 2;
                        (*tm)->count++;
                        if (pal)
                            njSetFlagAddrAllTexture(globalIndex, 2, (*tm)->texinfo.texaddr);
                    }
                }
            }
            njTexFclose();
            return 1;
        case 2:
            switch (tn->attr & 0xa0000000) {
            case 0:
                _nj_load_texinfo_ptr_ = njTexMemList(globalIndex);
                if ((err = njLoadTexMemFromFile(tn, _nj_load_texinfo_ptr_)) < 0) {
                    njEntryTexMemList(tm, _nj_load_texinfo_ptr_, globalIndex, 0, bank);
                    (*tm)->dummy = -err;
                    (*tm)->count = 0;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    njTexFclose();
                    return -1;
                } else {
                    njEntryTexMemList(tm, _nj_load_texinfo_ptr_, globalIndex, 2, bank);
                    (*tm)->dummy = 0;
                    njSetTextureParam(*tm);
                    if (pal)
                        njSetPaletteBankLN(*tm, bank);
                }
                break;
            case 0x80000000:
                _nj_load_texinfo_ptr_ = njTexMemList(globalIndex);
                if ((err = njLoadCacheFromFile(tn, _nj_load_texinfo_ptr_)) < 0) {
                    njEntryTexMemList(tm, _nj_load_texinfo_ptr_, globalIndex, 0, bank);
                    (*tm)->dummy = -err;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    njTexFclose();
                    return -1;
                } else {
                    njEntryTexMemList(tm, _nj_load_texinfo_ptr_, globalIndex, 1, bank);
                    (*tm)->dummy = 0;
                }
                break;
            case 0x20000000:
                _nj_load_texinfo_ptr_ = njTexMemList(globalIndex);
                if ((err = njLoadTexMemFromFile(tn, _nj_load_texinfo_ptr_)) < 0) {
                    njEntryTexMemList(tm, _nj_load_texinfo_ptr_, globalIndex, 0, bank);
                    (*tm)->dummy = -err;
                    (*tm)->count = 0;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    njTexFclose();
                    return -1;
                } else {
                    if ((err = njTexDownloadCache(0, _nj_load_texinfo_ptr_)) == 0) {
                        njEntryTexMemList(tm, _nj_load_texinfo_ptr_, globalIndex, 2, bank);
                        _nj_texerr_.n = n;
                        _nj_texerr_.globalIndex = globalIndex;
                        return -1;
                    }
                    njEntryTexMemList(tm, _nj_load_texinfo_ptr_, globalIndex, 3, bank);
                    (*tm)->dummy = 0;
                    njSetTextureParam(*tm);
                    if (pal)
                        njSetPaletteBankLN(*tm, bank);
                }
                break;
            }
            njTexFclose();
            break;
        }
    } else {
        njMemCopy(&_nj_load_texinfo_work_.texsurface, &_nj_tex_err_surface, 40);
        njEntryTexMemList(tm, &_nj_load_texinfo_work_, -1, 0, bank);
        (*tm)->dummy = 3;
        (*tm)->count = 0;
        _nj_texerr_.n = n;
        _nj_texerr_.globalIndex = globalIndex;
        return -1;
    }
    return 1;
}

typedef struct {
    Uint32 magic;
    Uint32 size;
    Uint32 globalIndex;
} NJS_GBIX;

typedef struct {
    Uint32 magic;
    Uint32 size;
    Uint32 type;
    Uint16 nWidth;
    Uint16 nHeight;
} NJS_PVRT;

Sint32 njLoadMemoryTexture(NJS_TEXLIST *texlist, Uint32 n)
{
    NJS_TEXMEMLIST **tm;
    NJS_TEXMEMLIST **ptm;
    NJS_TEXMEMLIST *mlist, *ml;
    NJS_TEXNAME *tn;
    NJS_TEXNAME *prev;
    NJS_TEXINFO *info;
    NJS_PVRT pvr;
    NJS_GBIX gbix;
    Uint32 len;
    Uint32 id;
    Sint32 err;
    Sint32 idx, idx2;
    Sint32 pal;
    Uint32 globalIndex;
    Uint32 bank;
    Sint32 mode;
    Uint32 flag;
    Uint32 i;
    Sint8 *base;
    Uint32 ofs;

    bank = -1;
    tn = &texlist->textures[n];
    tm = (NJS_TEXMEMLIST **)&tn->texaddr;
    if (tn->attr & 0x10000) {
        if (n > 0) {
            prev = &texlist->textures[n - 1];
            ptm = (NJS_TEXMEMLIST **)&prev->texaddr;
            bank = (tn->texaddr & 0xfc000000) >> 26;
            idx = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
            if (_nj_texmemlist[idx].texflag & 1)
                njEntryTexMemList(tm, &(*ptm)->texinfo, globalIndex, 3, bank);
            else
                njEntryTexMemList(tm, &(*ptm)->texinfo, globalIndex, 2, bank);
            (*tm)->dummy = 0;
            njSetTextureParam(*tm);
            njSetPaletteBankLN(*tm, bank);
            return 1;
        }
    }
    if (tn->attr & 0x800000) {
        info = tn->filename;
        globalIndex = tn->texaddr;
        base = info->texaddr;
        ofs = 0;
        idx = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
        do {
            njMemCopy(&id, base + ofs, 4);
            switch (id) {
            case 0x58494247:
                njMemCopy(&gbix, base + ofs, 12);
                ofs += gbix.size + 8;
                break;
            case 0x54525650:
                njMemCopy(&pvr, base + ofs, 16);
                ofs += 16;
                info->texsurface.nWidth = pvr.nWidth;
                info->texsurface.nHeight = pvr.nHeight;
                info->texsurface.Type = pvr.type << 16;
                break;
            default:
                ofs = 0;
                id = 0x54525650;
                break;
            }
        } while (id != 0x54525650);
        *(Uint32 *)&info->texaddr += ofs;
        if (idx < 0)
            mode = 2;
        else
            mode = 1;
        pal = 0;
    } else if (texlist->textures[n].attr & 0x1000000) {
        globalIndex = texlist->textures[n].texaddr & 0x3ffffff;
        bank = (tn->texaddr & 0xfc000000) >> 26;
        idx = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
        info = tn->filename;
        base = info->texaddr;
        do {
            njMemCopy(&id, base + ofs, 4);
            switch (id) {
            case 0x58494247:
                njMemCopy(&gbix, base + ofs, 12);
                ofs += gbix.size + 8;
                break;
            case 0x54525650:
                njMemCopy(&pvr, base + ofs, 16);
                ofs += 16;
                info->texsurface.nWidth = pvr.nWidth;
                info->texsurface.nHeight = pvr.nHeight;
                info->texsurface.Type = pvr.type << 16;
                break;
            default:
                ofs = 0;
                id = 0x54525650;
                break;
            }
        } while (id != 0x54525650);
        *(Uint32 *)&info->texaddr += ofs;
        if (idx < 0) {
            mode = 2;
        } else {
            idx2 = njSearchTexList3(_nj_texmemlist, _nj_texmemsize, globalIndex, bank);
            if (idx2 < 0)
                mode = 0;
            else
                mode = 1;
        }
        pal = 1;
    } else {
        info = tn->filename;
        base = info->texaddr;
        ofs = 0;
        flag = 1;
        do {
            njMemCopy(&id, base + ofs, 4);
            switch (id) {
            case 0x58494247:
                njMemCopy(&gbix, base + ofs, 12);
                ofs += gbix.size + 8;
                globalIndex = gbix.globalIndex;
                flag = 0;
                break;
            case 0x54525650:
                njMemCopy(&pvr, base + ofs, 16);
                ofs += 16;
                info->texsurface.nWidth = pvr.nWidth;
                info->texsurface.nHeight = pvr.nHeight;
                info->texsurface.Type = pvr.type << 16;
                break;
            default:
                ofs += 4;
                njMemCopy(&len, base + ofs, 4);
                ofs += len + 4;
                break;
            }
        } while (id != 0x54525650);
        *(Uint32 *)&info->texaddr += ofs;
        if (flag) {
            while (njSearchTexList(_nj_texmemlist, _nj_texmemsize, _nj_user_globalIndex) != -1)
                _nj_user_globalIndex--;
            globalIndex = _nj_user_globalIndex;
        }
        pal = njCheckPaletteType(pvr.type & 0xff00);
        if (pal == 1) {
            bank = (tn->texaddr & 0xfc000000) >> 26;
            idx = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
            if (idx < 0) {
                mode = 2;
            } else {
                idx2 = njSearchTexList3(_nj_texmemlist, _nj_texmemsize, globalIndex, bank);
                if (idx2 < 0)
                    mode = 0;
                else
                    mode = 1;
            }
        } else {
            if (globalIndex == -1) {
                njEntryTexMemList(tm, info, globalIndex, 0, -1);
                (*tm)->dummy = 9;
                (*tm)->count = 0;
                _nj_texerr_.texerr = 9;
                return -1;
            }
            idx = njSearchTexList(_nj_texmemlist, _nj_texmemsize, globalIndex);
            if (idx < 0)
                mode = 2;
            else
                mode = 1;
        }
    }
    switch (mode) {
    case 0:
        ml = &_nj_texmemlist[idx];
        mlist = ml;
        flag = ml->texflag;
        if (flag & 2) {
            switch (tn->attr & 0xa0000000) {
            case 0:
                njEntryTexMemList(tm, &_nj_texmemlist[idx].texinfo, globalIndex, 2, bank);
                (*tm)->dummy = 0;
                (*tm)->count = 1;
                njSetTextureParam(*tm);
                njSetPaletteBankLN(*tm, bank);
                break;
            case 0x80000000:
            case 0x20000000:
                if (!(mlist->texflag & 1)) {
                    if ((err = njTexDownloadCache(0, info)) == 0) {
                        njEntryTexMemList(tm, &_nj_texmemlist[idx].texinfo, globalIndex, 0, bank);
                        (*tm)->dummy = -err;
                        _nj_texerr_.n = n;
                        _nj_texerr_.globalIndex = globalIndex;
                        return -1;
                    }
                    njEntryTexMemList(tm, &_nj_texmemlist[idx].texinfo, globalIndex, 2, bank);
                    (*tm)->texinfo.texaddr = info->texaddr;
                    (*tm)->dummy = 0;
                    (*tm)->count = 1;
                    njSetTextureParam(*tm);
                    njSetPaletteBankLN(*tm, bank);
                    for (i = 0; i < _nj_texmemsize; i++) {
                        if (_nj_texmemlist[i].globalIndex == globalIndex) {
                            _nj_texmemlist[i].texflag |= 1;
                            _nj_texmemlist[i].texinfo.texaddr = (*tm)->texinfo.texaddr;
                        }
                    }
                } else {
                    njEntryTexMemList(tm, &_nj_texmemlist[idx].texinfo, globalIndex, 3, bank);
                    (*tm)->dummy = 0;
                    (*tm)->count = 1;
                    njSetTextureParam(*tm);
                    njSetPaletteBankLN(*tm, bank);
                }
                break;
            }
        } else {
            switch (tn->attr & 0xa0000000) {
            case 0:
                if ((err = njLoadTexMemFromCache(tn, &_nj_texmemlist[idx].texinfo)) < 0) {
                    njEntryTexMemList(tm, &_nj_texmemlist[idx].texinfo, globalIndex, 0, bank);
                    (*tm)->dummy = -err;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    return -1;
                } else {
                    njEntryTexMemList(tm, &_nj_texmemlist[idx].texinfo, globalIndex, 1, bank);
                    (*tm)->dummy = 0;
                    (*tm)->count = 1;
                    njSetFlagAddrAllTexture(globalIndex, 2, (*tm)->texinfo.texaddr);
                }
                break;
            case 0x80000000:
                njEntryTexMemList(tm, &_nj_texmemlist[idx].texinfo, globalIndex, 1, bank);
                break;
            case 0x20000000:
                if ((err = njLoadTexMemFromCache(tn, &_nj_texmemlist[idx].texinfo)) < 0) {
                    njEntryTexMemList(tm, &_nj_texmemlist[idx].texinfo, globalIndex, 0, bank);
                    (*tm)->dummy = -err;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    return -1;
                } else {
                    njEntryTexMemList(tm, &_nj_texmemlist[idx].texinfo, globalIndex, 1, bank);
                    (*tm)->dummy = 0;
                    (*tm)->count = 1;
                    njSetFlagAddrAllTexture(globalIndex, 2, (*tm)->texinfo.texaddr);
                }
            }
        }
        break;
    case 1:
        *tm = &_nj_texmemlist[idx];
        switch (tn->attr & 0xa0000000) {
        case 0:
            if ((*tm)->texflag & 2) {
                (*tm)->count++;
            } else {
                if ((err = njLoadTexMemFromCache(tn, &(*tm)->texinfo)) < 0) {
                    (*tm)->dummy = -err;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    return -1;
                } else {
                    (*tm)->dummy = 0;
                    (*tm)->texflag |= 2;
                    (*tm)->count++;
                    njSetTextureParam(*tm);
                    if (pal)
                        njSetFlagAddrAllTexture(globalIndex, 2, (*tm)->texinfo.texaddr);
                }
            }
            break;
        case 0x80000000:
            if (!((*tm)->texflag & 1)) {
                if ((err = njTexDownloadCache(0, info)) == 0) {
                    (*tm)->dummy = -err;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    return -1;
                } else {
                    (*tm)->texinfo.texaddr = info->texaddr;
                    (*tm)->texflag |= 1;
                }
            }
            break;
        case 0x20000000:
            if ((*tm)->texflag & 2) {
                (*tm)->count++;
                if (!((*tm)->texflag & 1)) {
                    if ((err = njTexDownloadCache(0, info)) == 0) {
                        (*tm)->dummy = -err;
                        _nj_texerr_.n = n;
                        _nj_texerr_.globalIndex = globalIndex;
                        return -1;
                    }
                    (*tm)->texinfo.texaddr = info->texaddr;
                    (*tm)->texflag |= 1;
                }
            } else {
                if ((err = njLoadTexMemFromCache(tn, &(*tm)->texinfo)) < 0) {
                    (*tm)->dummy = -err;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    return -1;
                } else {
                    (*tm)->dummy = 0;
                    (*tm)->texflag |= 2;
                    (*tm)->count++;
                    njSetTextureParam(*tm);
                    if (pal)
                        njSetFlagAddrAllTexture(globalIndex, 2, (*tm)->texinfo.texaddr);
                }
            }
            break;
        }
        break;
    case 2:
        switch (tn->attr & 0xa0000000) {
        case 0:
            _nj_load_texinfo_ptr_ = njTexMemList(globalIndex);
            njMemCopy(_nj_load_texinfo_ptr_, info, 44);
            if ((err = njLoadTexMemFromMemory(tn, _nj_load_texinfo_ptr_)) < 0) {
                njMemCopy(&_nj_load_texinfo_work_.texsurface, &_nj_load_texinfo_ptr_->texsurface,
                          40);
                njEntryTexMemList(tm, _nj_load_texinfo_ptr_, globalIndex, 0, bank);
                (*tm)->dummy = -err;
                (*tm)->count = 0;
                _nj_texerr_.n = n;
                _nj_texerr_.globalIndex = globalIndex;
                return -1;
            } else {
                njEntryTexMemList((NJS_TEXMEMLIST **)&tn->texaddr, _nj_load_texinfo_ptr_,
                                  globalIndex, 2, bank);
                (*tm)->dummy = 0;
                njSetTextureParam(*tm);
                if (pal)
                    njSetPaletteBankLN(*tm, bank);
            }
            break;
        case 0x80000000:
            _nj_load_texinfo_ptr_ = njTexMemList(globalIndex);
            njMemCopy(_nj_load_texinfo_ptr_, info, 44);
            if ((err = njTexDownloadCache(0, _nj_load_texinfo_ptr_)) == 0) {
                njEntryTexMemList(tm, _nj_load_texinfo_ptr_, globalIndex, 0, bank);
                (*tm)->dummy = -err;
                (*tm)->count = 0;
                _nj_texerr_.n = n;
                _nj_texerr_.globalIndex = globalIndex;
                return -1;
            }
            njEntryTexMemList(tm, _nj_load_texinfo_ptr_, globalIndex, 1, bank);
            break;
        case 0x20000000:
            _nj_load_texinfo_ptr_ = njTexMemList(globalIndex);
            njMemCopy(_nj_load_texinfo_ptr_, info, 44);
            if ((err = njLoadTexMemFromMemory(tn, _nj_load_texinfo_ptr_)) < 0) {
                njMemCopy(&_nj_load_texinfo_work_.texsurface, &_nj_load_texinfo_ptr_->texsurface,
                          40);
                njEntryTexMemList(tm, _nj_load_texinfo_ptr_, globalIndex, 0, bank);
                (*tm)->dummy = -err;
                (*tm)->count = 0;
                _nj_texerr_.n = n;
                _nj_texerr_.globalIndex = globalIndex;
                return -1;
            } else {
                if ((err = njTexDownloadCache(0, _nj_load_texinfo_ptr_)) == 0) {
                    njEntryTexMemList(tm, _nj_load_texinfo_ptr_, globalIndex, 2, bank);
                    (*tm)->dummy = -err;
                    (*tm)->count = 0;
                    _nj_texerr_.n = n;
                    _nj_texerr_.globalIndex = globalIndex;
                    return -1;
                }
                njEntryTexMemList(tm, _nj_load_texinfo_ptr_, globalIndex, 3, bank);
                njSetTextureParam(*tm);
                (*tm)->dummy = 0;
                if (pal)
                    njSetPaletteBankLN(*tm, bank);
            }
            break;
        }
        break;
    }
    return 1;
}
