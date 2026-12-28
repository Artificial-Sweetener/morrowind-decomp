// WorldController::CreateFilters.
#include <windows.h>
#include <stdio.h>
#include <game/fader.h>
#include <game/node_properties.h>
#include <game/node_transform.h>
#include <game/string_buffer.h>
#include <game/vector3.h>
#include <game/world_controller.h>

extern const NiPoint3 g_kPaletteWhite;            // 0x007de818
extern char g_szTextures[];                      // 0x00775a58

static inline void SetFaderName(Fader* pFader, const char* pcName) {
    if (pFader->m_spNode) NODE_PROPERTIES(pFader->m_spNode)->SetName(pcName);
}

// The faders lie between the view plane and the cursor, one behind the other.
void WorldController::CreateFilters() {   // 0x00411400
    float fViewDepth = g_pWorldController->GetProjectionDistance();
    float fRange = NODE_TRANSFORM(g_pWorldController->GetCursorNode())->m_kLocalPosition.y;
    fRange -= fViewDepth;
    float fDepth = fRange * 0.5f + fViewDepth;
    if (m_pTransitionFader) {
        m_pTransitionFader->SetDepth(fDepth);
    } else {
        m_pTransitionFader = new Fader(fDepth, 1);
        SetFaderName(m_pTransitionFader, "Transition Fader");
    }
    float fGap = fRange * 0.0625f;
    fDepth += fGap;
    if (m_pSunglareFader) {
        m_pSunglareFader->SetDepth(fDepth);
    } else {
        m_pSunglareFader = new Fader(fDepth, 1);
        SetFaderName(m_pSunglareFader, "SunGlare Fader");
    }
    fDepth += fGap;
    if (m_pWerewolfFader) {
        m_pWerewolfFader->SetDepth(fDepth);
    } else {
        m_pWerewolfFader = new Fader(fDepth, 1);
        SetFaderName(m_pWerewolfFader, "Werewolf Fader");
        m_pWerewolfFader->SetColor(g_kPaletteWhite, false);
        sprintf(g_kThreadSafeStringBuffer.Get(), "%s\\werewolfOverlay.tga", g_szTextures);
        m_pWerewolfFader->SetTexture(g_kThreadSafeStringBuffer.Get());
    }
    fDepth += fGap;
    if (m_pBlindnessFader) {
        m_pBlindnessFader->SetDepth(fDepth);
    } else {
        m_pBlindnessFader = new Fader(fDepth, 1);
        SetFaderName(m_pBlindnessFader, "Blindness Fader");
    }
    if (!GetPrivateProfileInt("General", "ShowHitFader", 1, ".\\Morrowind.ini")) return;
    fDepth += fGap;
    if (m_pHitFader) {
        m_pHitFader->SetDepth(fDepth);
    } else {
        m_pHitFader = new Fader(fDepth, 0);
        SetFaderName(m_pHitFader, "Hit Fader");
        m_pHitFader->SetColor(g_kPaletteWhite, true);
        sprintf(g_kThreadSafeStringBuffer.Get(), "%s\\BM_Player_hit_01.tga", g_szTextures);
        m_pHitFader->SetTexture(g_kThreadSafeStringBuffer.Get());
    }
}
