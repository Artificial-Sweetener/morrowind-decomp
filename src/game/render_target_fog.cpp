// WorldControllerRenderTarget: drawing the fog of war of the map.
#include <game/game.h>
#include <game/render_target.h>
#include <game/screen_polygon.h>
#include <game/world_controller.h>
#include <ni/NiRenderer.h>

extern const NiColor g_kPaletteBlack;              // 0x007de804

// The next functions of NiRenderer.
struct BackgroundRenderer : public NiRenderer {
    virtual void VirtualSlot6C();
    virtual void GetBackgroundColor(NiColor& kColor);   // 0x70
};

// What WorldController::m_pMapController starts with.
class ToggleGroup {
public:
    void SaveAndEnableAll();                       // 0x00421450
    void RestoreAll();                             // 0x004214b0
};

// Out of line in the original too.
struct ScreenPolygonList {
    void AddFirstEmpty(const ScreenPolygonPointer& spPolygon);   // 0x00430fb0
};

static inline void AddScreenPolygon(NiCamera* pCamera, ScreenPolygon* pPolygon) {
    ((ScreenPolygonList*)&((DrawingCamera*)pCamera)->m_kScreenPolygons)->AddFirstEmpty(pPolygon);
}

static inline void UnlockMovie() {
    if (g_pGame->m_pLoadScreenManager) g_pGame->m_pLoadScreenManager->UnlockMovie();
}

static inline void DrawFogCamera(WorldControllerRenderCamera::CameraData& kCameraData) {
    ((DrawingCamera*)(NiCamera*)kCameraData.GetCamera())->Click(false);
}

#define CAMERA ((DrawingCamera*)(NiCamera*)m_kCameraData.GetCamera())

// A place is a sixteenth of the texture.
void WorldControllerRenderTarget::DrawFogSquare(RenderedTexturePointer spTexture, short sX, short sY, float fSize) {
    if (g_pGame->m_pLoadScreenManager) g_pGame->m_pLoadScreenManager->LockMovie();
    m_pRenderer->SetRenderTarget((RenderedTexture*)spTexture);
    ScreenPolygon* pSquare = m_spFogSquare.m_pObject;
    AddScreenPolygon(m_kCameraData.GetCamera(), pSquare);

    NiPoint3 kCorner;
    fSize *= 1.0f / 16.0f;
    float fHalf = fSize * 0.5f;
    NiPoint3* pVertices = m_spFogSquare.m_pObject->m_pVertices;
    float fX = sX * (1.0f / 16.0f);
    fX -= fHalf;
    float fY = sY * (1.0f / 16.0f);
    fY -= fHalf;
    pVertices[0] = NiPoint3(fX, fY, 0.5f);
    pVertices[1] = NiPoint3(fX + fSize, fY, 0.5f);
    pVertices[2] = NiPoint3(fX + fSize, fY + fSize, 0.5f);
    kCorner = NiPoint3(fX, fY + fSize, 0.5f);
    pVertices[3] = kCorner;

    DrawFogCamera(m_kCameraData);
    ScreenPolygon* pDrawn = m_spFogSquare.m_pObject;
    CAMERA->RemoveScreenPolygon(pDrawn);
    m_pRenderer->SetRenderTarget(0);
    UnlockMovie();
}

void WorldControllerRenderTarget::DrawFogOfWar(RenderedTexturePointer spTexture, const unsigned int* puiSeen,
    bool bSmallSquares) {   // 0x0042fc60
    if (g_pGame->m_pLoadScreenManager) g_pGame->m_pLoadScreenManager->LockMovie();
    m_pRenderer->SetRenderTarget((RenderedTexture*)spTexture);
    NiColor kOldBackground;
    ((BackgroundRenderer*)(NiRenderer*)m_pRenderer)->GetBackgroundColor(kOldBackground);
    m_pRenderer->SetBackgroundColor(g_kPaletteBlack);
    CAMERA->Clear(DrawingCamera::CLEAR_ALL);
    ((ToggleGroup*)g_pWorldController->m_pMapController)->SaveAndEnableAll();

    float fSize = 5.0f;
    if (bSmallSquares) fSize = 3.0f;
    if (puiSeen) {
        for (unsigned short usX = 0; usX < 16; usX++) {
            for (unsigned short usY = 0; usY < 16; usY++) {
                int iBit = usX + usY * 16;
                int iWord = iBit / 32;
                if (puiSeen[iWord] & (1 << (iBit - iWord * 32))) DrawFogSquare(spTexture, usX, usY, fSize);
            }
        }
    }

    ((ToggleGroup*)g_pWorldController->m_pMapController)->RestoreAll();
    m_pRenderer->SetBackgroundColor(kOldBackground);
    m_pRenderer->SetRenderTarget(0);
    if (g_pGame->m_pLoadScreenManager) g_pGame->m_pLoadScreenManager->UnlockMovie();
}
