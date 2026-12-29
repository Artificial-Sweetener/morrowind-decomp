// LoadScreenManager::ShowSplash: puts a picture over the whole screen.
#include <windows.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/load_screen_manager.h>
#include <game/screen_polygon.h>
#include <game/world_controller.h>

extern const NiPoint3 g_kPaletteWhite;                     // 0x007de818

// 1 if the file is there, with the path it was found at in pcFound.
int ResolveAssetPath(const char* pcPath, char* pcFound);   // 0x0047a960

#define SPLASH_CAMERA \
    ((DrawingCamera*)(NiCamera*)g_pWorldController->m_kSplashscreenCamera.m_kCameraData.GetCamera())

static inline void SetVertex(NiPoint3& kPt, float fX, float fY) {
    kPt.x = fX;
    kPt.y = fY;
    kPt.z = 0.5f;
}

// Keeping the depth setup together leaves both SetFlag calls out of line.
static inline void SetSplashDepth(LoadScreenManager* pManager, ZBufferProperty* pZBuffer) {
    pZBuffer->SetTesting(true);
    pZBuffer->SetWriting(false);
    pManager->m_spSplash->SetProperty(pZBuffer);
}

static inline bool HasWorldController() { return g_pWorldController != 0; }

// The last two arguments are never read. Without a path the screen goes black.
void LoadScreenManager::ShowSplash(const char* pcPath, bool bUnknown2, bool bUnknown3) {   // 0x00458dd0
    if (g_pDataHandler && g_pDataHandler->m_bCellTestRunning) return;
    StopMovie(true);
    m_bSplashAfterMovie = false;
    if (m_iState == LOAD_SCREEN_SPLASH) {
        SetSplashImage(pcPath);
        return;
    }
    if (pcPath && *pcPath) {
        if (!m_spSplash) {
            m_iState = LOAD_SCREEN_SPLASH;
            m_spSplash = 0;
            NiPoint3 akVertices[4];
            TexturePoint akTexture[4];
            PackedColor akColors[4];
            SetVertex(akVertices[0], 0.0f, 0.0f);
            SetVertex(akVertices[1], 1.0f, 0.0f);
            SetVertex(akVertices[2], 1.0f, 1.0f);
            SetVertex(akVertices[3], 0.0f, 1.0f);
            akTexture[0].Set(0.0f, 1.0f);
            akTexture[1].Set(1.0f, 1.0f);
            akTexture[2].Set(1.0f, 0.0f);
            akTexture[3].Set(0.0f, 0.0f);
            PackedColor kWhite(1.0f, 1.0f, 1.0f, 1.0f);
            akColors[3] = akColors[2] = akColors[1] = akColors[0] = kWhite;
            m_spSplash = new ScreenPolygon(4, akVertices, akTexture, akColors);
            {
                NiPointer<MaterialProperty> spMaterial = new MaterialProperty;
                spMaterial->SetEmittance(g_kPaletteWhite);
                spMaterial->SetAlpha(1.0f);
                m_spSplash->SetProperty(spMaterial);
                spMaterial = 0;
                AlphaProperty* pAlpha = new AlphaProperty;
                pAlpha->SetBlending(false);
                m_spSplash->SetProperty(pAlpha);
            }
            char acFound[MAX_PATH];
            if (ResolveAssetPath(pcPath, acFound)) {
                TextureFormatPreferences kPreferences = { 1, 0, 0 };
                TexturingProperty* pTexturing = new TexturingProperty;
                m_spSplash->SetProperty(pTexturing);
                Texture* pTexture = CreateSourceTexture(acFound, &kPreferences);
                if (pTexture) {
                    pTexturing->SetBaseTexture(pTexture);
                } else {
                    m_iState = LOAD_SCREEN_BLACK;
                    m_spSplash = 0;
                    return;
                }
            } else {
                ReportWarning("Splash screen image %s not found.", pcPath);
            }
            NiPointer<ZBufferProperty> spZBuffer = new ZBufferProperty;
            SetSplashDepth(this, spZBuffer);
            if (spZBuffer) spZBuffer = 0;
        }
        if (HasWorldController() && &g_pWorldController->m_kSplashscreenCamera.m_kCameraData &&
            (NiCamera*)g_pWorldController->m_kSplashscreenCamera.m_kCameraData.GetCamera() && m_spSplash) {
            SPLASH_CAMERA->AddScreenPolygon(m_spSplash);
        }
    } else {
        m_iState = LOAD_SCREEN_BLACK;
        m_spSplash = 0;
    }
}
