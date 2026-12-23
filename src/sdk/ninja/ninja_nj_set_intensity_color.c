/* @unit 8c2224e0-8c2226e4 @shc 5.1r08 -noextra */
typedef struct {
    float a;
    float r;
    float g;
    float b;
} NJS_ARGB;

typedef struct {
    unsigned int RenderState;
    int ParamType;
    int ListType;
    int ColorType;
    int UVFormat;
    int DepthMode;
    int CullingMode;
    int ScreenCoordination;
    int ShadingMode;
    int SelectModifier;
    int bZWriteDisable;
    int SRCBlendingMode;
    int DSTBlendingMode;
    int bSRCSel;
    int bDSTSel;
    int FogMode;
    int bUseSpecular;
    int bUseAlpha;
    int bIgnoreTextureAlpha;
    int ClampUV;
    int FlipUV;
    int FilterMode;
    int bSuperSampleMode;
    int MipMapAdjust;
    int TextureShadingMode;
    int bColorClamp;
    int PaletteBank;
    void *pTextureSurfaceDesc;
    float fFaceColorAlpha;
    float fFaceColorRed;
    float fFaceColorGreen;
    float fFaceColorBlue;
    float fOffsetColorAlpha;
    float fOffsetColorRed;
    float fOffsetColorGreen;
    float fOffsetColorBlue;
} KMVERTEXCONTEXT;

extern KMVERTEXCONTEXT *_nj_current_ctx_;
extern void kmProcessVertexRenderState(KMVERTEXCONTEXT *);
extern void kmSetVertexRenderState(KMVERTEXCONTEXT *);
extern void kmySetCullingValue();

void njSetIntensityColor(NJS_ARGB *face, NJS_ARGB *offset)
{
    _nj_current_ctx_->fFaceColorAlpha = face->a;
    _nj_current_ctx_->fFaceColorRed = face->r;
    _nj_current_ctx_->fFaceColorGreen = face->g;
    _nj_current_ctx_->fFaceColorBlue = face->b;
    _nj_current_ctx_->fOffsetColorAlpha = offset->a;
    _nj_current_ctx_->fOffsetColorRed = offset->r;
    _nj_current_ctx_->fOffsetColorGreen = offset->g;
    _nj_current_ctx_->fOffsetColorBlue = offset->b;
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njZBufferMode(int mode)
{
    _nj_current_ctx_->RenderState = 0x1;
    switch (mode) {
    case 1:
        _nj_current_ctx_->DepthMode = 6;
        break;
    case 0:
        _nj_current_ctx_->DepthMode = 7;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njMipmapAdjust(int adjust)
{
    _nj_current_ctx_->RenderState = 0x10000;
    _nj_current_ctx_->MipMapAdjust = adjust;
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njTextureFilterMode(int mode)
{
    _nj_current_ctx_->RenderState = 0x4000;
    switch (mode) {
    case 0:
        _nj_current_ctx_->FilterMode = 0;
        break;
    case 1:
        _nj_current_ctx_->FilterMode = 2;
        break;
    case 2:
        _nj_current_ctx_->FilterMode = 1;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njSuperSampleMode(int mode)
{
    _nj_current_ctx_->RenderState = 0x8000;
    switch (mode) {
    case 1:
        _nj_current_ctx_->bSuperSampleMode = 1;
        break;
    case 0:
        _nj_current_ctx_->bSuperSampleMode = 0;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njTextureClampMode(int mode)
{
    _nj_current_ctx_->RenderState = 0x1000;
    switch (mode) {
    case 0:
        _nj_current_ctx_->ClampUV = 0;
        break;
    case 1:
        _nj_current_ctx_->ClampUV = 1;
        break;
    case 2:
        _nj_current_ctx_->ClampUV = 2;
        break;
    case 3:
        _nj_current_ctx_->ClampUV = 3;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njTextureFlipMode(int mode)
{
    _nj_current_ctx_->RenderState = 0x2000;
    switch (mode) {
    case 0:
        _nj_current_ctx_->FlipUV = 0;
        break;
    case 1:
        _nj_current_ctx_->FlipUV = 1;
        break;
    case 2:
        _nj_current_ctx_->FlipUV = 2;
        break;
    case 3:
        _nj_current_ctx_->FlipUV = 3;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njPolygonCullingSize(void)
{
    kmySetCullingValue();
}
