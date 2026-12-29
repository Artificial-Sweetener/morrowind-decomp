// One effect hitting a target, including reflection, absorption and hostile casts.
#include <list>
#include <stdlib.h>
#include <windows.h>
#include <mmsystem.h>
#include <game/crime_event.h>
#include <game/magic_effect.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/spell_effects.h>
#include <game/util.h>
#include <game/world_controller.h>

void UpdateActiveMagicEffectIcons();   // 0x005e2480

// These small accessors affect VC6 inlining of the two list insertions.
static inline MobileActor* FiringActorOf(MobileProjectile* pProjectile) { return pProjectile->m_pFiringActor; }
static inline signed char ActorTypeOf(MobileActor* pMobile) { return pMobile->m_cActorType; }
static inline ProcessManager* GetProcessManager(MobManager* pManager) { return pManager->m_pProcessManager; }

const int MAGIC_EFFECT_STATE_BEGINNING = 4;
const short EFFECT_ID_SPELL_ABSORPTION = 67;
const short EFFECT_ID_REFLECT = 68;

bool MagicSourceInstance::SpellHit(Reference* pHitReference, int iEffectIndex) {
    CrimeEvent kCrime;
    ActiveMagicEffect kActive;
    kActive.Reset();

    bool bApply = true;
    Effect* pEffects = m_kSourceCombo.GetSourceEffects();
    Reference* pTarget = pHitReference;
    MobileActor* pMobile = (MobileActor*)pTarget->GetAttachedMobileObject();
    MobileActor* pCaster = 0;
    if (m_pCaster) pCaster = (MobileActor*)m_pCaster->GetAttachedMobileObject();

    // Reflection changes the recipient but leaves the original hit reference intact.
    if (m_pCaster != pHitReference) {
        switch (pHitReference->GetBaseObject()->m_kObjectType.Get()) {
        case OBJECT_TYPE_CREATURE:
        case OBJECT_TYPE_CREATURE_CLONE:
        case OBJECT_TYPE_NPC:
        case OBJECT_TYPE_NPC_CLONE:
            for (ActiveMagicEffectIterator it = pMobile->m_kActiveMagicEffects.begin(); it != pMobile->m_kActiveMagicEffects.end(); it++) {
                switch ((*it).m_sMagicEffectID) {
                case EFFECT_ID_REFLECT:
                    if (rand() % 100 <= (*it).m_usUnresistedMagnitude
                        && !m_pTarget && m_pCaster->GetAttachedMobileObject()) {
                        MobileObject* pCastingMobile = m_pCaster->GetAttachedMobileObject();
                        if (pCastingMobile != g_pWorldController->GetMobilePlayer()
                            || !(g_auiEffectFlags[pEffects[iEffectIndex].m_sEffectID] & EFFECT_FLAG_UNREFLECTABLE)) {
                            if (g_pVFXReflect) PlaySpellVFX(this, 1.0f, NiPoint3::ZERO, pTarget, 0, g_pVFXReflect, iEffectIndex, 0);
                            pTarget = m_pCaster;
                            pMobile = (MobileActor*)pTarget->GetAttachedMobileObject();
                        }
                    }
                    break;
                case EFFECT_ID_SPELL_ABSORPTION:
                    if (rand() % 100 <= (*it).m_usUnresistedMagnitude) {
                        if (g_pVFXAbsorb) PlaySpellVFX(this, 1.0f, NiPoint3::ZERO, pTarget, 0, g_pVFXAbsorb, iEffectIndex, 0);
                        bApply = false;
                    }
                    break;
                }
                if (pTarget != pHitReference) break;
            }
            break;
        }
    }

    MobileObject* pHitMobile = pHitReference->GetAttachedMobileObject();
    MobileObject* pPlayer = g_pWorldController->GetMobilePlayer();
    if (pHitMobile == pPlayer
        && (g_auiEffectFlags[pEffects[iEffectIndex].m_sEffectID] & EFFECT_FLAG_UNREFLECTABLE)) bApply = false;
    if ((!m_pCaster || !m_pCaster->GetAttachedMobileObject())
        && (g_auiEffectFlags[pEffects[iEffectIndex].m_sEffectID] & EFFECT_FLAG_CASTER_LINKED)) bApply = false;

    // Retire earlier casts from the same source unless the effect forbids a recast.
    if (bApply) {
        unsigned int uiSerial = g_pWorldController->m_pMagicInstanceController->GetSerialForTarget(pMobile, 0);
        while (uiSerial) {
            if (uiSerial != m_uiSerialNumber) {
                MagicSourceInstance* pOther = g_pWorldController->m_pMagicInstanceController->GetInstanceFromSerial(uiSerial);
                if (pOther && (pOther->m_pCaster == m_pCaster || (!pOther->m_pCaster && !pCaster))
                    && pOther->m_kCastingItem.m_pItemData == m_kCastingItem.m_pItemData
                    && pOther->m_kSourceCombo.m_pGeneric == m_kSourceCombo.m_pGeneric) {
                    if (g_auiEffectFlags[m_kSourceCombo.GetSourceEffects()[iEffectIndex].m_sEffectID] & EFFECT_FLAG_NON_RECASTABLE) {
                        pTarget = 0;
                        pMobile = 0;
                        bApply = false;
                    } else {
                        pOther->RetireEffectsOnReference(pTarget);
                    }
                }
            }
            uiSerial = g_pWorldController->m_pMagicInstanceController->GetSerialForTarget(pMobile, uiSerial);
        }
    }

    if (bApply) {
        MagicEffectInstance kInstance;
        memset(&kInstance, 0, sizeof(kInstance));
        kInstance.m_pTarget = pTarget;
        kInstance.m_iState = MAGIC_EFFECT_STATE_BEGINNING;
        m_aEffects[iEffectIndex].SetAt(pTarget->GetObjectID(), kInstance);

        // Keeping the serial in a local preserves VC6 register selection for the effect fields.
        unsigned int uiSourceSerial = m_uiSerialNumber;
        kActive.m_uiMagicInstanceSerial = uiSourceSerial;
        kActive.m_ucMagicInstanceEffectIndex = (unsigned char)iEffectIndex;
        kActive.m_bIsHarmful = (g_auiEffectFlags[m_kSourceCombo.GetSourceEffects()[iEffectIndex].m_sEffectID] & EFFECT_FLAG_HARMFUL) != 0;
        kActive.m_bIsIllegalSummon = (g_auiEffectFlags[m_kSourceCombo.GetSourceEffects()[iEffectIndex].m_sEffectID] & EFFECT_FLAG_ILLEGAL_DAEDRA) != 0;
        kActive.m_usDuration = (unsigned short)m_kSourceCombo.GetSourceEffects()[iEffectIndex].m_iDuration;
        kActive.m_usUnresistedMagnitude = (unsigned short)m_kSourceCombo.GetSourceEffects()[iEffectIndex].m_iMagnitudeMin;
        if (m_kSourceCombo.GetSourceEffects()[iEffectIndex].m_cAttributeID == -1) {
            kActive.m_cSkillOrAttributeID = m_kSourceCombo.GetSourceEffects()[iEffectIndex].m_cSkillID;
        } else {
            kActive.m_cSkillOrAttributeID = m_kSourceCombo.GetSourceEffects()[iEffectIndex].m_cAttributeID;
        }
        kActive.m_sMagicEffectID = m_kSourceCombo.GetSourceEffects()[iEffectIndex].m_sEffectID;

        if (pMobile) {
            ((std::list<ActiveMagicEffect>&)pMobile->m_kActiveMagicEffects).push_back(kActive);
            if (pCaster && pHitReference != m_pCaster
                && (g_auiEffectFlags[pEffects[iEffectIndex].m_sEffectID] & EFFECT_FLAG_HARMFUL)) {
                if (m_pMagicProjectile && FiringActorOf(m_pMagicProjectile)) {
                    FiringActorOf(m_pMagicProjectile)->m_kActionData.SetHitTarget(pMobile, 0);
                }
                if (pCaster->CountsHitAsHostile(pMobile)) {
                    if (!pCaster->GetFlagInCombat() || !pMobile->GetFlagInCombat()) {
                        pCaster->AlertAlliesAgainst(pCaster, pMobile);
                    }
                    int iTargetState = pMobile->GetFriendsState224();
                    int iCasterState = pCaster->GetFriendsState224();
                    if (iCasterState != 2 && iTargetState == -1) {
                        if (ActorTypeOf(pMobile) && pCaster->m_kListFriendlyActors.Contains(g_pWorldController->GetMobilePlayer())) {
                            pMobile->m_uiActorFlags |= MOBILE_FLAG_ATTACKED;
                        }
                        pMobile->SetFriendsState224(0);
                        pCaster->SetFriendsState224(1);

                        kCrime.m_pCriminal = pCaster;
                        kCrime.m_fTimestamp = (float)timeGetTime();
                        kCrime.m_iType = CRIME_TYPE_ATTACK;
                        kCrime.m_strBountyKey = g_szEmptyString;
                        *(NiPoint3*)kCrime.m_afPosition = *pCaster->GetReferencePosition();
                        kCrime.m_pVictim = pMobile;
                        if (ActorTypeOf(pMobile) == ACTOR_TYPE_NPC) {
                            kCrime.m_pVictimFaction = ((MobileNPC*)pMobile)->GetNPCInstance()->GetFaction();
                        }
                        if (GetProcessManager(g_pWorldController->m_pMobManager)->DetectAttack(pMobile)) {
                            GetProcessManager(g_pWorldController->m_pMobManager)->CheckAlarmRadius(pMobile, kCrime.m_pWitnesses);
                        }
                        if (!GetProcessManager(g_pWorldController->m_pMobManager)->DetectByActor(pMobile, pCaster)) {
                            pMobile->m_uiActorFlags |= MOBILE_FLAG_CRITTABLE;
                        }
                        kCrime.m_pWitnesses->AddTail(pMobile->m_pAIPlanner);
                        if (kCrime.m_pWitnesses->m_uiCount) {
                            AsStdList(kCrime.m_pCriminal->m_kCommittedCrimes).push_back(kCrime);
                        }
                    }
                }
            }
            if (pMobile == g_pWorldController->GetMobilePlayer()) UpdateActiveMagicEffectIcons();
        }
    }
    return bApply;
}
