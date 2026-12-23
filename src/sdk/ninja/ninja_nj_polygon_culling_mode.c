/* @unit 8c2226e4-8c222738 @shc 5.1r08 -noextra */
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

void njPolygonCullingMode(int mode)
{
    _nj_current_ctx_->RenderState = 0x2;
    switch (mode) {
    case 0:
        _nj_current_ctx_->CullingMode = 0;
        break;
    case 1:
        _nj_current_ctx_->CullingMode = 1;
        break;
    case 2:
        _nj_current_ctx_->CullingMode = 2;
        break;
    case 3:
        _nj_current_ctx_->CullingMode = 3;
        break;
    }
    kmProcessVertexRenderState(_nj_current_ctx_);
    kmSetVertexRenderState(_nj_current_ctx_);
}
