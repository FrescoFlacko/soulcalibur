/* @unit 8c23c3e4-8c23c5e0 @fill 00:0900:0900 @poolalign 32 @shc 5.1r08 */
typedef unsigned int U32;
typedef struct {
    U32 offset;
    U32 value;
} KmiRegPair;
extern int _builtin_get_imask(void);
extern void kmiPurgeCache(void *line);
extern void kmiMemCopy4(void *dst, void *src, U32 size);
extern int kmiDMAtoTARequest(U32 target, U32 *source, U32 size, U32 flags, U32 **handle);
extern int kmiWaitForFinishDMA(U32 handle);
extern volatile U32 kmiLastFBCopyHandle;
extern volatile U32 kmiWaitFBCopy;
#pragma inline(kmiWriteRegister)

int kmiWriteRegister(U32 offset, U32 value)
{
    *(volatile U32 *)(0xa05f8000 + offset) = value;
    return 1;
}

void kmiPurgeMemory(U32 addr, U32 size)
{
    U32 line;
    U32 end = addr + size;

    for (line = addr; line <= end; line += 32) {
        kmiPurgeCache((void *)line);
    }
}

U32 kmiReadRegister(U32 offset)
{
    return *(volatile U32 *)(0xa05f8000 + offset);
}

int kmiCopyToPVRMemory(void *dst, void *src, U32 size)
{
    kmiMemCopy4((char *)dst + 0xa5000000, src, size);
    return 1;
}

int kmiCopyFromPVRMemory(void *dst, void *src, U32 size)
{
    kmiMemCopy4(dst, (char *)src + 0xa5000000, size);
    return 1;
}

int kmiCopyToFrameBuffer(U32 offset, U32 *src, U32 size)
{
    U32 *handle;
    U32 dma_size;
    int mask;

    mask = _builtin_get_imask();
    if (!(offset & 31) && !((U32)src & 31) && mask == 0) {
        kmiPurgeMemory((U32)src, size);
        dma_size = size & ~31;
        if (dma_size != 0) {
            while (kmiDMAtoTARequest(offset + 0x11000000, src, dma_size, 24, &handle) == 0x100) {
            }
            kmiLastFBCopyHandle = *handle;
        } else {
            kmiLastFBCopyHandle = 0;
        }
        if (size & 31) {
            offset += dma_size;
            src = (U32 *)((U32)src + dma_size);
            kmiMemCopy4((void *)(0xa4000000 + offset), src, size & 31);
        }
        if (kmiWaitFBCopy == 1) {
            kmiWaitForFinishDMA(kmiLastFBCopyHandle);
        }
    } else {
        kmiMemCopy4((void *)(0xa4000000 + offset), src, size);
    }
    return 1;
}

int kmiCopyFromFrameBuffer(U32 *dst, U32 offset, U32 size)
{
    kmiMemCopy4(dst, (void *)(0xa4000000 + offset), size);
    kmiPurgeMemory((U32)dst, size);
    return 1;
}

void kmiWriteRegisters(U32 count, KmiRegPair *settings)
{
    U32 i;

    for (i = 0; i < count; i++) {
        kmiWriteRegister(settings[i].offset, settings[i].value);
    }
}

int kmiCopyTextureToTexture(void)
{
    return 1;
}
