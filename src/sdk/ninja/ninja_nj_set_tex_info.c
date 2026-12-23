/* @unit 8c243b80-8c243bea @shc 5.1r08 -noextra */
typedef int Sint32;
typedef unsigned int Uint32;

Sint32 njSetTexInfo(Uint32 *type, Sint32 width, Sint32 height, Sint32 depth, Sint32 stride)
{
    switch (depth) {
    case 1:
        *type = 1;
        break;
    case 4:
        *type = 1;
        break;
    case 8:
        *type = 1;
        break;
    case 16:
        *type = 0;
        break;
    case 24:
        *type = 1;
        break;
    case 32:
        *type = 2;
        break;
    default:
        return -1;
    }
    if (width != height)
        *type |= 0x900;
    else if (stride != 0)
        *type |= 0x200;
    else
        *type |= 0x100;
    return 1;
}
