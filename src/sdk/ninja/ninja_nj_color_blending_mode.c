/* @unit 8c222738-8c22284c @shc 5.1r08 -noextra */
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

void njColorBlendingMode(int target, unsigned int mode)
{
    switch (mode) {
    case 0:
        mode = 0;
        break;
    case 1:
        mode = 1;
        break;
    case 2:
        mode = 2;
        break;
    case 3:
        mode = 3;
        break;
    case 4:
        mode = 4;
        break;
    case 5:
        mode = 5;
        break;
    case 6:
        mode = 6;
        break;
    case 7:
        mode = 7;
        break;
    case 8:
        mode = 8;
        break;
    case 9:
        mode = 9;
        break;
    case 10:
        mode = 10;
        break;
    case 11:
        mode = 11;
        break;
    }
    if (target == 0) {
        _nj_current_ctx_->RenderState = 0x40;
        _nj_current_ctx_->SRCBlendingMode = mode;
    }
    if (target == 1) {
        _nj_current_ctx_->RenderState = 0x80;
        _nj_current_ctx_->DSTBlendingMode = mode;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njSpecularMode(int mode)
{
    _nj_current_ctx_->RenderState = 0x200;
    switch (mode) {
    case 1:
        _nj_current_ctx_->bUseSpecular = 1;
        break;
    case 0:
        _nj_current_ctx_->bUseSpecular = 0;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}

void njAlphaMode(int mode)
{
    _nj_current_ctx_->RenderState = 0x400;
    switch (mode) {
    case 1:
        _nj_current_ctx_->bUseAlpha = 1;
        break;
    case 0:
        _nj_current_ctx_->bUseAlpha = 0;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}
