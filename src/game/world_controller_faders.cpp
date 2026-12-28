// WorldController: the screen faders and the open map. Function names are
// working names.
#include <game/data_handler.h>
#include <game/fader.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/ui.h>
#include <game/world_controller.h>

void UI_UpdateMapNotes();                           // 0x005e99c0: working name

void WorldController::UpdateScreenFaders() {   // 0x00411750
    if (m_pTransitionFader) {
        m_pTransitionFader->UpdateForFrame();
    }
    if (m_pHitFader) {
        if ((m_pMobManager && m_pMobManager->GetMobilePlayer() &&
             (!m_pMobManager ? 0 : m_pMobManager->GetMobilePlayer())->m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DEAD) ||
            (g_pDataHandler && g_pDataHandler->m_pNonDynamicData && g_pDataHandler->m_pNonDynamicData->m_bIsSavingOrLoading)) {
            m_pHitFader->FinishFade();
        }
        m_pHitFader->UpdateForFrame();
    }
}

void WorldController::FlashHitFader(float fUnused) {   // 0x004117d0
    if (m_pHitFader) {
        m_pHitFader->FadeIn(0.5f, 0);
    }
}

// How often the faders are suspended, and the alphas they had then (-1: none).
extern int g_iFadersSuspended;                      // 0x007c67e8
extern float g_fSuspendedSunglareAlpha;             // 0x00775e70
extern float g_fSuspendedBlindnessAlpha;            // 0x00775e74
extern float g_fSuspendedWerewolfAlpha;             // 0x00775e78
extern float g_fSuspendedHitAlpha;                  // 0x00775e7c

// Original quirk: a call to resume with nothing suspended suspends them.
void WorldController::SuspendFaders(bool bSuspend) {   // 0x004117f0
    if (bSuspend && g_iFadersSuspended) {
        g_iFadersSuspended++;
    } else if (!g_iFadersSuspended) {
        if (m_pSunglareFader) {
            g_fSuspendedSunglareAlpha = m_pSunglareFader->GetCurrentAlpha();
            m_pSunglareFader->Deactivate();
        }
        if (m_pBlindnessFader) {
            g_fSuspendedBlindnessAlpha = m_pBlindnessFader->GetCurrentAlpha();
            m_pBlindnessFader->Deactivate();
        }
        if (m_pWerewolfFader) {
            g_fSuspendedWerewolfAlpha = m_pWerewolfFader->GetCurrentAlpha();
            m_pWerewolfFader->Deactivate();
        }
        if (m_pHitFader) {
            g_fSuspendedHitAlpha = m_pHitFader->GetCurrentAlpha();
            m_pHitFader->Deactivate();
        }
        g_iFadersSuspended = 1;
    } else if (g_iFadersSuspended == 1) {
        if (m_pSunglareFader) {
            m_pSunglareFader->UpdateMaterialProperty(g_fSuspendedSunglareAlpha);
            m_pSunglareFader->Activate();
            g_fSuspendedSunglareAlpha = -1.0f;
        }
        if (m_pBlindnessFader) {
            m_pBlindnessFader->UpdateMaterialProperty(g_fSuspendedBlindnessAlpha);
            m_pBlindnessFader->Activate();
            g_fSuspendedBlindnessAlpha = -1.0f;
        }
        if (m_pWerewolfFader) {
            m_pWerewolfFader->UpdateMaterialProperty(g_fSuspendedWerewolfAlpha);
            m_pWerewolfFader->Activate();
            g_fSuspendedWerewolfAlpha = -1.0f;
        }
        if (m_pHitFader) {
            m_pHitFader->UpdateMaterialProperty(g_fSuspendedHitAlpha);
            m_pHitFader->Activate();
            g_fSuspendedHitAlpha = -1.0f;
        }
        g_iFadersSuspended = 0;
    } else {
        g_iFadersSuspended--;
    }
}

void WorldController::RefreshMapMenu() {   // 0x00420400
    if (UI_FindMenu(g_idMenuMap)) {
        UI_UpdateMapNotes();
    }
}
