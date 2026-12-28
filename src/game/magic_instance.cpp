// MagicInstanceController: finding a cast by its serial number, and ending casts.
#include <game/magic_instance.h>
#include <stdlib.h>

#include <game/data_handler.h>
#include <game/game_setting_ids.h>
#include <game/magic_effect_map.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/spell_effects.h>
#include <game/spell_list.h>
#include <game/ui.h>
#include <game/world_controller.h>

void UI_RemoveSpellFromGUIList(Spell* pSpell);   // 0x005e3bd0
void UpdateActiveMagicEffectIcons();             // 0x005e2480

MagicSourceInstance* MagicInstanceController::GetInstanceFromSerial(unsigned int uiSerial) {   // 0x004553b0
    if (uiSerial) {
        SerialMap::iterator it;
        it = m_mapSerialToInstance.find(uiSerial);
        if (it != m_mapSerialToInstance.end()) return it->second;
    }
    return 0;
}

// NOT MATCHING YET (0x00454df0): exact with Visual C++ 6 Service Pack 5's compiler; the release
// one reads the iterator find returns through the returned pointer, not from its own copy.
void MagicInstanceController::RetireItemConstantEffect(ItemData* pItemData) {   // 0x00454df0
    MagicSourceInstance* pSource = GetInstanceFromSerial(GetSerialForItem(pItemData, 0));
    while (pSource) {
        pSource->Retire();
        pSource->GetStateBlock()->m_iState = MAGIC_EFFECT_STATE_ENDING;
        pSource->Process(0.0f);
        RetireMagicBySerial(pSource->m_uiSerialNumber);
        pSource = GetInstanceFromSerial(GetSerialForItem(pItemData, 0));
    }
}

// NOT MATCHING YET (0x00454ec0): exact with Visual C++ 6 Service Pack 5's compiler; the release
// one reads the iterator find returns through the returned pointer, not from its own copy.
void MagicInstanceController::RetireMagicCastedByActor(Reference* pActor) {   // 0x00454ec0
    MagicSourceInstance* pSource = GetInstanceFromSerial(GetSerialForReference(pActor, 0));
    while (pSource) {
        pSource->Retire();
        pSource->GetStateBlock()->m_iState = MAGIC_EFFECT_STATE_ENDING;
        pSource->Process(0.0f);
        RetireMagicBySerial(pSource->m_uiSerialNumber);
        pSource = GetInstanceFromSerial(GetSerialForReference(pActor, 0));
    }
}

// The serial of the first cast at work on a reference.
static inline unsigned int GetFirstSerialOn(MagicInstanceController* pController, Reference* pReference) {
    MobileActor* pMobile = (MobileActor*)pReference->GetAttachedMobileObject();
    return pMobile ? pController->GetSerialForTarget(pMobile, 0) : 0;
}

// NOT MATCHING YET (0x00454f90): 202 of 211 bytes with Service Pack 5: the original keeps a
// separate "no actor" branch for each lookup, and compares the second one with the iterator in
// memory.
void MagicInstanceController::RetireMagicOnReference(Reference* pReference) {   // 0x00454f90
    MagicSourceInstance* pSource = GetInstanceFromSerial(GetFirstSerialOn(this, pReference));
    while (pSource) {
        pSource->RetireEffectsOnReference(pReference);
        pSource->Process(0.0f);
        pSource = GetInstanceFromSerial(GetFirstSerialOn(this, pReference));
    }
}

// Only spells and powers: the abilities, diseases and curses stay. The original
// passes over the first cast there is.
// NOT MATCHING YET (0x00455610): the original calls the serial map's find out of line here, ours
// is inlined (211 of 170 bytes with Service Pack 5).
void MagicInstanceController::InterruptCasting(Reference* pCaster) {   // 0x00455610
    CasterMap::iterator it;
    it = m_mapReferenceToSerial.find(pCaster);
    if (it == m_mapReferenceToSerial.end()) return;
    while (++it != m_mapReferenceToSerial.end()) {
        if (pCaster != it->first) continue;
        SerialMap::iterator itSource;
        itSource = m_mapSerialToInstance.find(it->second);
        if (itSource == m_mapSerialToInstance.end()) continue;
        MagicSourceInstance* pSource = itSource->second;
        if (pSource->m_kStateBlock.m_iState == 0 && pSource->GetSourceCombo()->m_ucSourceType == MAGIC_SOURCE_SPELL) {
            signed char cCastType = pSource->GetSourceCombo()->m_pSpell->m_cCastType;
            if (cCastType <= SPELL_CAST_SPELL || cCastType > SPELL_CAST_CURSE) {
                pSource->m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_ENDING;
            }
        }
    }
}

const short EFFECT_ID_CORPRUS = 132;

static inline bool HasCorprus(Spell* pSpell) {
    for (int i = 0; i < 8; i++) {
        if (pSpell->m_akEffects[i].m_sEffectID == EFFECT_ID_CORPRUS) return true;
    }
    return false;
}

// Corprus is a blight that a cure for blight leaves alone.
// NOT MATCHING YET (0x004556c0): exact with Visual C++ 6 Service Pack 5's compiler; the release
// one reads the iterator find returns through the returned pointer, not from its own copy.
void MagicInstanceController::ClearSpellEffect(Reference* pReference, int iCastType, unsigned int uiChance, bool bRemoveSpell) {   // 0x004556c0
    if (!pReference->GetAttachedMobileObject() || !pReference->GetAttachedMobileObject()->IsActor()) return;
    MobileActor* pMobile = (MobileActor*)pReference->GetAttachedMobileObject();
    if (!pMobile) return;
    ActiveMagicEffectList* pEffects = &pMobile->m_kActiveMagicEffects;
    if (!pEffects || !pEffects->m_uiCount) return;
    ActiveMagicEffectNode* pNode = pEffects->m_pHead->m_pNext;
    while (pNode != pEffects->m_pHead) {
        MagicSourceInstance* pSource = GetInstanceFromSerial(pNode->m_kData.m_uiMagicInstanceSerial);
        if (!pSource || !pNode->m_kData.m_uiMagicInstanceSerial) {
            pNode = pNode->m_pNext;
            continue;
        }
        pNode = pNode->m_pNext;
        if (pSource->m_kSourceCombo.m_ucSourceType != MAGIC_SOURCE_SPELL) continue;
        if (pSource->m_kSourceCombo.m_pSpell->m_cCastType != iCastType) continue;
        if ((unsigned int)(rand() % 100) > uiChance) continue;
        if (iCastType == SPELL_CAST_BLIGHT && HasCorprus(pSource->m_kSourceCombo.m_pSpell)) continue;
        pSource->RetireEffectsOnReference(pReference);
        pNode = pEffects->m_pHead->m_pNext;
        if (bRemoveSpell) {
            pMobile->GetSpellList()->RemoveByObject(pSource->m_kSourceCombo.m_pSpell);
            Actor* pActor = pMobile->GetActorBase();
            if (pActor->IsActorInstance()) pActor->GetBaseActor()->SetObjectModified(true);
            else pActor->SetObjectModified(true);
            if (pMobile == g_pWorldController->GetMobilePlayer()) {
                UI_RemoveSpellFromGUIList(pSource->m_kSourceCombo.m_pSpell);
                UpdateActiveMagicEffectIcons();
            }
            pNode = pEffects->m_pHead->m_pNext;
        }
    }
}

// NOT MATCHING YET (0x00455880): 510 bytes with Service Pack 5, 4 differ: the original reloads
// the list of effects after the jump back to the loop, ours before it.
void MagicInstanceController::RemoveSpellsByEffect(Reference* pReference, int iEffectID, unsigned int uiChance) {   // 0x00455880
    MobileActor* pMobile = (MobileActor*)pReference->GetAttachedMobileObject();
    ActiveMagicEffectList* pEffects = &pMobile->m_kActiveMagicEffects;
    for (ActiveMagicEffectNode* pNode = pEffects->m_pHead->m_pNext; pNode != pEffects->m_pHead; pNode = pNode->m_pNext) {
        unsigned int uiEffect = pNode->m_kData.m_ucMagicInstanceEffectIndex;
        if (pNode->m_kData.m_sMagicEffectID == iEffectID && (unsigned int)(rand() % 100) <= uiChance) {
            MagicSourceInstance* pSource = GetInstanceFromSerial(pNode->m_kData.m_uiMagicInstanceSerial);
            MagicEffectMap* pMap = &pSource->m_aEffects[uiEffect];
            MagicEffectMap::Item* pItem = GetFirstItem(pMap);
            while (pItem) {
                const char* pcTargetID;
                MagicEffectInstance kInstance;
                GetNextItem(pMap, pItem, pcTargetID, kInstance);
                if (kInstance.m_pTarget == pReference) {
                    kInstance.m_iState = MAGIC_EFFECT_STATE_ENDING;
                    pMap->SetAt(pcTargetID, kInstance);
                }
            }
        }
    }
}
