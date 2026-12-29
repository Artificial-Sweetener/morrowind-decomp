// WorldControllerRenderTarget: making it, choosing what it shows, and drawing.
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/game.h>
#include <game/load_screen_manager.h>
#include <game/pointer_assign.h>
#include <game/render_target.h>
#include <game/screen_polygon.h>
#include <game/water_controller.h>
#include <game/weather_controller.h>
#include <ni/NiCamera.h>
#include <ni/NiRenderer.h>

#define CLEAR_COLOR_AND_DEPTH 5                            // for DrawingCamera::Clear

extern const NiColor g_kPaletteBlack;                      // 0x007de804

// Starts out as 5, 2, 3.
struct TargetPreferences : public TextureFormatPreferences {
    TargetPreferences();                                   // 0x0042e260
};

// The renderer sorts what it draws with this (NiAccumulator).
struct SortingRenderer : public NiRenderer {
    NiPointer<NiRefObject> m_spSorter;                     // +0x08
};

static inline void SetSorter(NiRenderer* pRenderer, NiRefObject* pSorter) {
    AssignPointer(((SortingRenderer*)pRenderer)->m_spSorter, pSorter);
}

static inline NiRefObject* GetSorter(NiRenderer* pRenderer) { return ((SortingRenderer*)pRenderer)->m_spSorter; }
static inline void SetRenderTarget(NiRenderer* pRenderer, Texture* pTexture) { pRenderer->SetRenderTarget(pTexture); }
static inline void SetBackground(NiRenderer* pRenderer, const NiColor& kColor) { pRenderer->SetBackgroundColor(kColor); }

static inline WaterController* GetWaterController() { return g_pDataHandler->m_pWaterController; }
static inline Cell* GetInteriorCell() { return g_pDataHandler->m_pCurrentInteriorCell; }

// The movie of the loading screen uses the same renderer, from another thread.
static inline void LockLoadScreenMovie() {
    if (g_pGame->m_pLoadScreenManager) g_pGame->m_pLoadScreenManager->LockMovie();
}
static inline void UnlockLoadScreenMovie() {
    if (g_pGame->m_pLoadScreenManager) g_pGame->m_pLoadScreenManager->UnlockMovie();
}

// NiColor with NetImmerse's constructors.
struct FogColor : public NiColor {
    FogColor(float fRed, float fGreen, float fBlue) {
        r = fRed;
        g = fGreen;
        b = fBlue;
    }
    FogColor(const NiColor& kColor) {
        r = kColor.r;
        g = kColor.g;
        b = kColor.b;
    }
};

static inline void SetCameraScene(NiCamera* pCamera, NiNode* pScene) { ((DrawingCamera*)pCamera)->m_spScene = pScene; }

WorldControllerRenderTarget::WorldControllerRenderTarget() {   // 0x0042d1e0
    m_bMap = false;
    m_pucPickPixels = 0;
    m_pSavedMaterials = 0;
    m_pSavedAlphas = 0;
    Clear();
}

WorldControllerRenderTarget::~WorldControllerRenderTarget() {   // 0x0042d2a0
    if (m_pucPickPixels) operator delete(m_pucPickPixels);
    delete m_pSavedMaterials;
    delete m_pSavedAlphas;
    if (m_pUnknown64) operator delete(m_pUnknown64);
    Clear();
}

void WorldControllerRenderTarget::SetScene(NiNode* pScene) {   // 0x0042ed30
    m_pOtherScene = pScene;
    if (pScene) SetCameraScene(m_kCameraData.GetCamera(), m_pOtherScene);
    else SetCameraScene(m_kCameraData.GetCamera(), GetSceneRoot());
}

// The numbers are the edges of the view at distance 1.
void WorldControllerRenderTarget::SetView(const RenderView* pView, int iSize) {   // 0x0042eb30
    WorldControllerRenderCamera::SetView(pView);
    m_uiRendererWidth = pView->m_iWidth;
    m_uiRendererHeight = pView->m_iHeight;
    m_iWidth = (unsigned short)iSize;
    m_iHeight = (unsigned short)iSize;
    if (!m_bMap) {
        DrawingCamera* pCamera = (DrawingCamera*)(NiCamera*)m_kCameraData.GetCamera();
        NiFrustum kFrustum = pCamera->GetViewFrustum();
        kFrustum.m_fLeft = -0.085f;
        kFrustum.m_fRight = 0.085f;
        kFrustum.m_fTop = 0.18f;
        kFrustum.m_fBottom = -0.17f;
        pCamera->SetViewFrustum(kFrustum);
    } else {
        DrawingCamera* pCamera = (DrawingCamera*)(NiCamera*)m_kCameraData.GetCamera();
        NiFrustum kFrustum;
        kFrustum.m_fLeft = -0.004096f;
        kFrustum.m_fRight = 0.004096f;
        kFrustum.m_fTop = 0.004096f;
        kFrustum.m_fBottom = -0.004096f;
        kFrustum.m_fNear = 1000.0f;
        kFrustum.m_fFar = 10000000.0f;
        pCamera->SetViewFrustum(kFrustum);
    }
    if (m_pRenderer) {
        TextureFormatPreferences kPreferences;
        kPreferences.m_iPixelLayout = 5;
        kPreferences.m_iMipmaps = 0;
        kPreferences.m_iAlpha = 2;
        m_spRenderedTexture = CreateRenderedTexture(m_iWidth, m_iHeight, m_pRenderer, &kPreferences);
    }
}

// Draws the scene into the texture, and puts the renderer back as it was.
void WorldControllerRenderTarget::Draw(bool bSkipReadback) {   // 0x0042e320
    if (!m_spRenderedTexture) {
        DebugTrace("OffscreenSceneGraph::DrawMap(void) aborted, no image");
        return;
    }
    if (!m_spRenderedTexture->GetRendererData()) {
        AssignPointer(m_spRenderedTexture, 0);
        if (m_pRenderer) {
            TargetPreferences kPreferences;
            kPreferences.m_iMipmaps = 0;
            kPreferences.m_iAlpha = 2;
            AssignPointer(m_spRenderedTexture, CreateRenderedTexture(m_iWidth, m_iHeight, m_pRenderer, &kPreferences));
        }
    }
    static NiPointer<NiRefObject> s_spSavedSorter;
    LockLoadScreenMovie();
    SetRenderTarget(GetRenderer(), m_spRenderedTexture);
    SetBackground(GetRenderer(), g_kPaletteBlack);
    ((DrawingCamera*)(NiCamera*)m_kCameraData.GetCamera())->Clear(CLEAR_COLOR_AND_DEPTH);
    s_spSavedSorter = GetSorter(m_pRenderer);
    SetSorter(GetRenderer(), m_spSorter);
    ((DrawingCamera*)(NiCamera*)m_kCameraData.GetCamera())->Click(false);
    if (GetWaterController()->m_bUsePixelShader) GetWaterController()->Draw(m_kCameraData.GetCamera(), true);
    UpdateReadback(bSkipReadback);
    SetSorter(GetRenderer(), s_spSavedSorter);
    SetRenderTarget(GetRenderer(), 0);
    if (GetInteriorCell() && !GetInteriorCell()->BehavesAsExterior()) {
        FogColor kFogColor(0.0f, 0.0f, 0.0f);
        GetInteriorCell()->GetFogColor(&kFogColor);
        SetBackground(GetRenderer(), kFogColor);
    } else {
        FogColor kFogColor = g_pWorldController->m_pWeatherController->m_kCurrentFogColor;
        SetBackground(GetRenderer(), kFogColor);
    }
    UnlockLoadScreenMovie();
}
