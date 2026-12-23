/* @unit 8c234ea0-8c234ff8 @fill 00 @shc 5.1r08 -noextra */
typedef unsigned int Uint32;

extern Uint32 _nj_ImageByteSize[];
extern Uint32 _nj_SVQIndexSize[];
extern Uint32 _nj_SVQIndexSizeM[];

Uint32 njCalcTextureSize(Uint32 width, Uint32 height, Uint32 type)
{
    Uint32 level;
    Uint32 fmt;

    switch (width) {
    default:
        return 0;
    case 8:
        level = 7;
        break;
    case 16:
        level = 6;
        break;
    case 32:
        level = 5;
        break;
    case 64:
        level = 4;
        break;
    case 128:
        level = 3;
        break;
    case 256:
        level = 2;
        break;
    case 512:
        level = 1;
        break;
    case 1024:
        level = 0;
    }

    fmt = type & 0xff00;
    switch (fmt) {
    case 0x100:
    case 0xd00:
    case 0x900:
    case 0xb00:
        return (width * height) * 2;
        break;
    case 0x200:
        return _nj_ImageByteSize[level];
        break;
    case 0x300:
        return (width * height) / 4 + 0x800;
        break;
    case 0x1000:
        return _nj_SVQIndexSize[level] + (width * height) / 4;
        break;
    case 0x400:
        return (_nj_ImageByteSize[level] + 4) / 8 + 0x800;
        break;
    case 0x1100:
        return (_nj_ImageByteSize[level] + 4) / 8 + _nj_SVQIndexSizeM[level];
        break;
    case 0x500:
        return (width * height) / 2;
        break;
    case 0x600:
        return (_nj_ImageByteSize[level] + 4) / 4;
        break;
    case 0x700:
        return width * height;
        break;
    case 0x800:
        return (_nj_ImageByteSize[level] + 4) / 2;
        break;
    }
    return 0;
}
