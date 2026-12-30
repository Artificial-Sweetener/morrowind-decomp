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
// The separate locals keep the second lookup in RetireMagicOnReference
// inlined through find, with a call to lower_bound.
static inline unsigned int GetFirstSerialOn(MagicInstanceController* pController, Reference* pReference) {
    MobileObject* pObject = pReference->GetAttachedMobileObject();
    MobileActor* pMobile = (MobileActor*)pObject;
    if (pMobile) {
        unsigned int uiSerial = pController->GetSerialForTarget(pMobile, 0);
        return uiSerial;
    } else {
        return 0;
    }
}

void MagicInstanceController::RetireMagicOnReference(Reference* pReference) {   // 0x00454f90
    MagicSourceInstance* pSource = GetInstanceFromSerial(GetFirstSerialOn(this, pReference));
    while (pSource) {
        pSource->RetireEffectsOnReference(pReference);
        pSource->Process(0.0f);
        pSource = GetInstanceFromSerial(GetFirstSerialOn(this, pReference));
    }
}

// Together with the state getters this leaves the serial map's find out of line.
static inline int SourceType(MagicSourceCombo* pCombo) { return pCombo->m_ucSourceType; }

// Only spells and powers: the abilities, diseases and curses stay. The original
// passes over the first cast there is.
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
        if (pSource->GetStateBlock()->m_iState == 0 && SourceType(pSource->GetSourceCombo()) == MAGIC_SOURCE_SPELL) {
            signed char cCastType = pSource->GetSourceCombo()->m_pSpell->m_cCastType;
            if (cCastType <= SPELL_CAST_SPELL || cCastType > SPELL_CAST_CURSE) {
                pSource->GetStateBlock()->m_iState = MAGIC_EFFECT_STATE_ENDING;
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

// Ends every effect of the kind on the reference, each with the given chance in percent.
void MagicInstanceController::RemoveSpellsByEffect(Reference* pReference, int iEffectID, unsigned int uiChance) {   // 0x00455880
    MagicEffectMap::Item* pItem = 0;
    MobileActor* pMobile = (MobileActor*)pReference->GetAttachedMobileObject();
    ActiveMagicEffectList* pEffects = &pMobile->m_kActiveMagicEffects;
    for (ActiveMagicEffectNode* pNode = pEffects->m_pHead->m_pNext; pNode != pEffects->m_pHead; pNode = pNode->m_pNext) {
        unsigned int uiEffect = pNode->m_kData.m_ucMagicInstanceEffectIndex;
        if (pNode->m_kData.m_sMagicEffectID == iEffectID && (unsigned int)(rand() % 100) <= uiChance) {
            MagicSourceInstance* pSource = GetInstanceFromSerial(pNode->m_kData.m_uiMagicInstanceSerial);
            pItem = GetFirstItem(&pSource->m_aEffects[uiEffect]);
            while (pItem) {
                const char* pcTargetID;
                MagicEffectInstance kInstance;
                GetNextItem(&pSource->m_aEffects[uiEffect], pItem, pcTargetID, kInstance);
                if (kInstance.m_pTarget == pReference) {
                    kInstance.m_iState = MAGIC_EFFECT_STATE_ENDING;
                    pSource->m_aEffects[uiEffect].SetAt(pcTargetID, kInstance);
                }
            }
        }
    }
}
