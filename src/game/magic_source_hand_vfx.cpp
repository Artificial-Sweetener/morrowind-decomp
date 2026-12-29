// The glow on a caster's hands while a spell is being cast.
#include <game/body_part_manager.h>
#include <game/hand_vfx_queues.h>
#include <game/magic_instance.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/spell_effects.h>
#include <game/vfx_manager.h>
#include <game/world_controller.h>

// In first person the player's own reference has no hands to show: the glow goes on
// the first-person body.
void MagicSourceInstance::ShowHandVFX(int iEffectIndex) {   // 0x00512c10
    if (!g_pVFXHands || !m_pCaster) return;
    BodyPartManager* pManager;
    MobileObject* pCasterMobile = m_pCaster->GetAttachedMobileObject();
    if (pCasterMobile == g_pWorldController->GetMobilePlayer()) {
        if (g_pWorldController->GetMobilePlayer()->Is3rdPerson()) {
            pManager = (BodyPartManager*)m_pCaster->GetAttachedBodyPartManager();
        } else {
            pManager = (BodyPartManager*)g_pWorldController->GetMobilePlayer()->m_pFirstPersonReference->GetAttachedBodyPartManager();
        }
    } else {
        pManager = (BodyPartManager*)m_pCaster->GetAttachedBodyPartManager();
    }
    if (!pManager) return;

    NiNode* pHand = pManager->GetAttachNode(ATTACH_NODE_RIGHT_HAND);
    if (pHand) {
        VisualEffect* pEffect = PlaySpellVFX(this, 1.0f, NiPoint3::ZERO, 0, pHand, g_pVFXHands, iEffectIndex, false);
        if (pEffect) {
            MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
            if (m_pCaster == pPlayer->m_pReference) HandVFXQueues::ms_kRight.push_front(pEffect);
        }
    }
    pHand = pManager->GetAttachNode(ATTACH_NODE_LEFT_HAND);
    if (pHand) {
        VisualEffect* pEffect = PlaySpellVFX(this, 1.0f, NiPoint3::ZERO, 0, pHand, g_pVFXHands, iEffectIndex, false);
        if (pEffect) {
            MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
            if (m_pCaster == pPlayer->m_pReference) HandVFXQueues::ms_kLeft.push_front(pEffect);
        }
    }
}

void MagicSourceInstance::RemoveHandVFX() {   // 0x00512fe0
    if (!g_pVFXHands || !m_pCaster || !g_pWorldController->GetMobilePlayer()) return;
    BodyPartManager* pManager;
    MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
    if (m_pCaster == pPlayer->m_pReference) {
        if (g_pWorldController->GetMobilePlayer()->Is3rdPerson()) {
            pManager = (BodyPartManager*)m_pCaster->GetAttachedBodyPartManager();
        } else {
            pManager = (BodyPartManager*)g_pWorldController->GetMobilePlayer()->m_pFirstPersonReference->GetAttachedBodyPartManager();
        }
    } else {
        pManager = (BodyPartManager*)m_pCaster->GetAttachedBodyPartManager();
    }
    if (!pManager) return;

    if (m_pCaster == g_pWorldController->GetMobilePlayer()->m_pReference) {
        HandVFXQueues::ms_kRight.clear();
        HandVFXQueues::ms_kLeft.clear();
    }
    NiNode* pHand = pManager->GetAttachNode(ATTACH_NODE_RIGHT_HAND);
    if (pHand) g_pWorldController->m_pVFXManager->RemoveFromAVObject(pHand);
    pHand = pManager->GetAttachNode(ATTACH_NODE_LEFT_HAND);
    if (pHand) g_pWorldController->m_pVFXManager->RemoveFromAVObject(pHand);
}
