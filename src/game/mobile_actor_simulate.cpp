// MobileActor: the simulation step for an actor, including knockouts, death,
// fatigue, water and the time until a power can be used again.
#include <game/actor_animation_controller.h>
#include <game/ai_behavior.h>
#include <game/light.h>
#include <game/mobile_active.h>
#include <game/mobile_actor_base.h>
#include <game/power_map.h>
#include <game/ui.h>
#include <game/water_controller.h>
#include <game/world_controller.h>
#include <game/data_handler.h>
#include <game/cell.h>

bool ShouldBodyFloat(MobileActor* pActor);   // 0x0053b4c0
void UI_UpdateSwimFill(float fCurrent);     // 0x006300e0

enum {
    CELL_FLAG_HAS_WATER = 2,
    GMST_fFatigueSneakBase = 0x401,
    GMST_fFatigueSneakMult = 0x402
};

// MobileActor::IsPureSwimmer, as inlined here.
static inline bool IsOnlySwimmer(MobileActor* pActor) {
    if (((Actor*)pActor->m_pReference->m_pBaseObject)->CanSwim()
        && !((Actor*)pActor->m_pReference->m_pBaseObject)->CanWalk()
        && !((Actor*)pActor->m_pReference->m_pBaseObject)->CanFly()) return true;
    return false;
}

static inline bool IsSwimmingDeep(MobileActor* pActor, float fDepth) {
    if (!(pActor->GetCell()->m_uiCellFlags & CELL_FLAG_HAS_WATER)) return false;
    float fWaterLevel = GetCurrentWaterLevel();
    float fSwimHeight = pActor->m_pReference->m_kPosition.z;
    if (fSwimHeight >= fWaterLevel) return false;
    fSwimHeight += g_pWorldController->GetFloatGameSetting(GMST_fSwimHeightScale) * (pActor->m_usHeightRescaled * 0.03125f);
    if (!IsOnlySwimmer(pActor) && pActor->GetBasePositionIsUnderwater()) fWaterLevel += fDepth;
    if (fSwimHeight >= fWaterLevel) return false;
    return true;
}

static inline void SetAttackState(ActionData& kData, int iState) {
    kData.m_ucAnimStateAttack = iState;
}

void MobileActor::Simulate() {   // 0x00524070
    if (m_fSteerAwayTime > 0.0f) {
        float fDeltaTime = g_pWorldController->GetDeltaTime();
        m_fSteerAwayTime -= fDeltaTime;
    }
    if (GetActorBit(31)) {
        SetActorFlags(0x80000000, false);
        if (m_cActorType == ACTOR_TYPE_NPC && m_pReference) {
            m_pReference->UpdateBipedParts();
            UpdateOffhand();
        }
    }
    if (!IsActiveInline() || (m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DEAD
        && m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_CORPSE_FLOATING_UP
        && m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_CORPSE_FALLING)) return;

    if (m_kFatigue.GetCurrent() < 0.0f && !IsDyingOrDeadAnim()
        && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_KNOCKED_OUT
        && !(m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_READY && m_kActionData.m_ucAnimGroupCurrentAction == 0x23)) {
        if (m_pActorAnimationController) m_pActorAnimationController->StopTurning();
        SetAttackState(m_kActionData, ATTACK_STATE_KNOCKED_OUT);
        m_pReference->SetActionFlag(ACTION_FLAG_ON_KNOCKOUT);
        if (GetMovementBit(MOVEMENT_BIT_SWIMMING)) {
            m_kActionData.SetAIBehaviorState(AI_BEHAVIOR_CORPSE_FLOATING_UP);
            m_sGreetDuration = (short)g_pWorldController->GetGameSettingValue(GMST_iGreetDuration);
        }
    }
    if (m_kHealth.GetCurrent() < 1.0f && !IsDyingOrDeadAnim()) {
        if (ShouldBodyFloat(this)) WaterImpact(true);
        if (m_pActorAnimationController) {
            m_pActorAnimationController->StopTurning();
            m_pActorAnimationController->OnActorDeath();
        }
        SetAttackState(m_kActionData, ATTACK_STATE_DYING);
        m_kHealth.SetCurrentCapped(0.0f, true);
        Actor* pActor = GetActorBaseInline();
        if (pActor && pActor->IsActorInstance()) pActor->SetAIPackage(0, m_pReference);
        PlayVoiceover(4);
        if (m_pReference->m_pBaseObject->IsEssential()) {
            UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sKilledEssential), 0, true);
        }
    }
    UpdateVisuals();
    if (m_pLightMagicEffectData && IsDyingOrDeadAnim()) RemoveLight();
    RecoverFatigue();
    if (GetMovementBit(MOVEMENT_BIT_RUNNING)) {
        float fCost = g_pWorldController->GetFloatGameSetting(GMST_fFatigueRunBase);
        float fEncumbrance = m_kEncumbrance.GetNormalized();
        fCost += g_pWorldController->GetFloatGameSetting(GMST_fFatigueRunMult) * fEncumbrance;
        float fDeltaTime = g_pWorldController->GetDeltaTime();
        ModFatigue(-(fDeltaTime * fCost), true);
    }
    if (GetMovementBit(MOVEMENT_BIT_SNEAKING)) {
        float fCost = g_pWorldController->GetFloatGameSetting(GMST_fFatigueSneakBase);
        float fEncumbrance = m_kEncumbrance.GetNormalized();
        fCost += g_pWorldController->GetFloatGameSetting(GMST_fFatigueSneakMult) * fEncumbrance;
        float fDeltaTime = g_pWorldController->GetDeltaTime();
        ModFatigue(-(fDeltaTime * fCost), true);
    }
    if ((IsOnlySwimmer(this) || m_cActorType == ACTOR_TYPE_NPC) && GetMovementBit(MOVEMENT_BIT_SWIMMING)) {
        ApplySwimFatigueCost();
    }

    // A torch goes out as soon as the actor is deep enough to swim.
    if (m_pTorchSlot && m_pReference->GetAttachedLightData()) {
        if (IsSwimmingDeep(this, 64.0f)) BurnOutLight();
        else ((Light*)m_pTorchSlot->m_pObject)->UpdateFlickerPulse(m_pReference->GetAttachedLightData(), 0);
    }
    Inventory* pInventory = GetActorBaseInline()->GetInventory();
    if (pInventory && m_pLightMagicEffectData) pInventory->UpdateInternalLightFlicker(this);
    if (GetActorBit(3)) EnterLeaveSimulationByDistance();

    if (!GetMovementBit(MOVEMENT_BIT_SWIMMING) && IsSwimmingDeep(this, 0.0f)) {
        WaterImpact(true);
    } else if (!IsOnlySwimmer(this) && GetMovementBit(MOVEMENT_BIT_SWIMMING)
        && (GetActorBit(MOBILE_BIT_GROUND_COLLISION) || !IsSwimmingDeep(this, 64.0f))) {
        WaterImpact(false);
    }

    // Breathing uses the head height, except when the actor is knocked out.
    if (!IsOnlySwimmer(this) && GetBasePositionIsUnderwater() && !m_aiEffectAttributes[EFFECT_ATTRIBUTE_WATER_BREATHING]
        && (!g_pDataHandler->m_pCurrentInteriorCell || (g_pDataHandler->m_pCurrentInteriorCell->m_uiCellFlags & CELL_FLAG_HAS_WATER))
        && (m_cActorType || !((Actor*)m_pReference->m_pBaseObject)->CanSwim())
        && (m_usHeightRescaled * 0.03125f + GetReference()->m_kPosition.z < GetCurrentWaterLevel() || IsKnockedOut())) {
        if (GetFlagUnderwater()) {
            float fDeltaTime = g_pWorldController->GetDeltaTime();
            if (!IsDyingOrDeadAnim() && GetFlagBit25()) {
                if (!IsNotKnockedDownOrOut() && m_fHoldBreathTime > 0.0f) m_fHoldBreathTime = -1.0f;
                m_fHoldBreathTime -= fDeltaTime;
                if (m_cActorType == ACTOR_TYPE_PLAYER) UI_UpdateSwimFill(m_fHoldBreathTime);
                if (m_fHoldBreathTime < 0.0f) {
                    float fDamage = g_pWorldController->GetFloatGameSetting(GMST_fSuffocationDamage) * fDeltaTime;
                    ApplyHealthDamage(fDamage, false, false, false);
                }
            }
        } else {
            m_uiActorFlags |= MOBILE_FLAG_UNDERWATER;
        }
    } else if (GetFlagUnderwater()) {
        m_uiActorFlags &= ~MOBILE_FLAG_UNDERWATER;
        m_fHoldBreathTime = g_pWorldController->GetFloatGameSetting(GMST_fHoldBreathTime);
    }

    // Advance the iterator before removing a power whose 24 hours have elapsed.
    PowerMap* pPowers = GetPowers(this);
    PowerMap::Item* pItem = pPowers->GetFirstItem();
    while (pItem) {
        BaseObject* pPower;
        double dLastUsed;
        pPowers->GetNextItem(pItem, pPower, dLastUsed);
        if (g_pWorldController->GetSimulationTimestamp() > dLastUsed + 24.0) pPowers->RemoveAt(pPower);
    }
}
