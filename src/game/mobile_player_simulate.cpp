// One step of the player's simulation.
#include <stdio.h>
#include <game/actor.h>
#include <game/actor_animation_controller.h>
#include <game/ai_behavior.h>
#include <game/asset_files.h>
#include <game/attack_state.h>
#include <game/data_handler.h>
#include <game/inventory_data.h>
#include <game/item_data.h>
#include <game/light.h>
#include <game/magic_instance.h>
#include <game/mob_manager.h>
#include <game/mobile_active.h>
#include <game/point_argument.h>
#include <game/skill.h>
#include <game/string_buffer.h>
#include <game/string_map.h>
#include <game/ui.h>
#include <game/world_controller.h>
#include <ni/NiTMapRemove.h>

extern bool g_bClearCastReady;              // 0x007d16de: working name
extern float g_fSneakUseTime;               // 0x007d16e0
extern float g_fInteriorLowestZ;            // 0x007b217c
extern NiPoint3 g_kLastCellChangePosition;  // 0x007d1580
extern UI_ID g_idMenuSwimFillBar;           // 0x007d71d0
extern UI_ID g_idMenuMulti_sneak_icon;      // 0x007d4a0c
extern char g_szIconsDir[];                 // 0x00775a80
extern char g_szDefaultIconFormat[];        // 0x00775a64

void UpdateInventoryCharacterImage(int iForce);   // 0x005cd2a0
void UI_UpdateMagicChances();                     // 0x005e1c70
Element* UI_FindHelpLayerElement(int iID);        // 0x00595a10
void UI_ShowSwimFillBar();                        // 0x0062ffe0
void UI_UpdateSwimFill(float fCurrent);           // 0x006300e0
void CellChange(PointArgument kPosition, PointArgument kOrientation, Cell* pCell, int iUnknown);   // 0x0045cef0

const int GMST_fSneakUseDelay = 0x4AC;

typedef GameMapBase<BaseObject*, double> PlayerPowerMap;

static inline bool SameTime(float fValue, float fLimit) {
    if (fValue > fLimit) return fValue - fLimit < 0.001f;
    return fLimit - fValue < 0.001f;
}

static inline ProcessManager* GetProcessManager(MobManager* p) { return p->m_pProcessManager; }
static inline void SetAttackState(ActionData& kAction, unsigned char ucState) { kAction.m_ucAnimStateAttack = ucState; }

void MobilePlayer::Simulate() {
    if (g_bClearCastReady) {
        m_bCastReady = false;
        g_bClearCastReady = false;
    }
    if (!m_kCurrentSpell.m_pGeneric && GetFlagSpellReadied()) g_bClearCastReady = true;
    if (GetActorBit(31)) {
        m_uiActorFlags &= 0x7FFFFFFF;
        if (m_pFirstPersonReference && m_pReference) {
            m_pFirstPersonReference->UpdateBipedParts();
            m_pReference->UpdateBipedParts();
            UpdateInventoryCharacterImage(0);
            g_pWorldController->m_pInventoryData->ClearIcons(2);
            g_pWorldController->m_pInventoryData->AddInventoryItems(GetActorBase()->GetInventory(), 2);
            UI_UpdateInventoryTiles();
            UI_UpdateInventoryWindowTitle();
            g_pWorldController->GetMobilePlayer()->UpdateOffhand();
        }
    }
    if (m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DEAD
        && m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_CORPSE_FLOATING_UP
        && m_kActionData.m_cAIBehaviorState != AI_BEHAVIOR_CORPSE_FALLING) return;

    if (GetFlagInCombat()) {
        IteratedList* pTargets = GetTargetActorList();
        IteratedList::Node* pCursor = pTargets->m_pCursor;
        for (IteratedList::Node* pNode = pTargets->GetFirst(); pNode; pNode = pTargets->GetNext()) {
            MobileActor* pActor = (MobileActor*)pNode->m_pData;
            if (pActor && (!::IsActive(pActor) || pActor->m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DEAD
                || pActor->m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DYING)) pTargets->RemoveData(pActor);
        }
        unsigned int uiCount = pTargets->m_uiCount;
        pTargets->m_pCursor = pCursor;
        if (!uiCount) StopPlayerCombat();
    }
    UI_UpdateMagicChances();

    if (!GetMovementSwimming() && IsUnderwater(0.0f)) WaterImpact(true);
    else if (GetMovementSwimming() && (GetActorBit(MOBILE_BIT_GROUND_COLLISION) || !IsUnderwater(64.0f))) WaterImpact(false);
    if (m_kFatigue.GetCurrent() < 0.0f && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DEAD
        && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DYING
        && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_KNOCKED_OUT) {
        m_pActorAnimationController->StopTurning();
        SetAttackState(m_kActionData, ATTACK_STATE_KNOCKED_OUT);
        m_pReference->SetActionFlag(ACTION_FLAG_ON_KNOCKOUT);
        if (GetMovementSwimming()) {
            m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_CORPSE_FLOATING_UP;
            m_sGreetDuration = g_pWorldController->GetGameSettingValue(GMST_iGreetDuration);
            m_uiActorFlags |= MOBILE_FLAG_COMMANDED;
        }
    }
    if (m_kHealth.GetCurrent() < 1.0f && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DEAD
        && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DYING) {
        m_pActorAnimationController->StopTurning();
        m_pActorAnimationController->OnActorDeath();
        SetAttackState(m_kActionData, ATTACK_STATE_DYING);
        m_kHealth.SetCurrentCapped(0.0f, true);
        RetireMagic();
        g_pWorldController->m_pMagicInstanceController->m_bFlagNoProcess = true;
    }
    if (m_kHealth.GetCurrent() < 1.0f && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DEAD
        && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DYING) OnDeath();
    UpdateVisuals();
    if (m_pLightMagicEffectData && (m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DEAD
        || m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DYING)) RemoveSceneLight();
    SpendJailTime();
    RecoverFatigue();
    if (GetMovementBit(MOVEMENT_BIT_RUNNING)) ApplyRunFatigueCost();

    if (!g_pDataHandler->GetNonDynamicData()->m_bIsSavingOrLoading) {
        if (GetMovementSwimming()) {
            ApplySwimFatigueCost();
            if (m_kFatigue.GetCurrent() > 0.0f && m_kActionData.m_cAIBehaviorState == AI_BEHAVIOR_CORPSE_FLOATING_UP) {
                m_uiActorFlags &= ~MOBILE_FLAG_COMMANDED;
                m_kActionData.m_cAIBehaviorState = AI_BEHAVIOR_UNDECIDED;
            }
        }
        if (m_pTorchSlot && m_pReference->GetAttachedLightData()) {
            ItemData* pItemData = m_pTorchSlot->m_pItemData;
            bool bBurnedOut = ((Light*)m_pTorchSlot->m_pObject)->UpdateFlickerPulse(
                m_pReference->GetAttachedLightData(), (int)pItemData);
            if (GetMovementSwimming()) {
                g_pDataHandler->AddSoundById("Torch Out", m_pReference, 0, 250, 1.0f, 0);
                bBurnedOut = true;
            } else if (!bBurnedOut && pItemData && pItemData->m_fTimeLeft != 0.0f
                       && !SameTime(pItemData->m_fTimeLeft, -1.0f)) {
                pItemData->m_fTimeLeft -= g_pWorldController->GetDeltaTime();
                if (pItemData->m_fTimeLeft < 0.0f) bBurnedOut = true;
            }
            if (bBurnedOut) BurnOutLight();
        }
        if (m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DEAD && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DYING) {
            if (!CanBreathe()) {
                if (GetFlagUnderwater()) UpdateHeldBreath(g_pWorldController->GetDeltaTime());
                else m_uiActorFlags |= MOBILE_FLAG_UNDERWATER;
                if (!UI_FindHelpLayerElement((unsigned short)g_idMenuSwimFillBar)) {
                    UI_ShowSwimFillBar();
                    UI_UpdateSwimFill(m_fHoldBreathTime);
                }
            } else if (GetFlagUnderwater()) {
                m_uiActorFlags &= ~MOBILE_FLAG_UNDERWATER;
                SetHoldBreathTime(g_pWorldController->GetFloatGameSetting(GMST_fHoldBreathTime));
                if (UI_FindHelpLayerElement((unsigned short)g_idMenuSwimFillBar)) UI_CloseSwimFillBar();
            }
        }
    }

    // Advance the iterator before removing an expired power.
    PlayerPowerMap* pPowers = (PlayerPowerMap*)m_aPowers;
    PlayerPowerMap::Item* pItem = pPowers->GetFirstItem();
    while (pItem) {
        BaseObject* pPower;
        double dLastUsed;
        pPowers->GetNextItem(pItem, pPower, dLastUsed);
        if (g_pWorldController->GetSimulationTimestamp() > dLastUsed + 24.0) pPowers->RemoveAt(pPower);
    }
    Inventory* pInventory = GetActorBase()->GetInventory();
    if (pInventory) pInventory->UpdateInternalLightFlicker(this);

    if (g_pDataHandler->m_pCurrentInteriorCell && m_pReference->m_kPosition.z < g_fInteriorLowestZ - 900.0f) {
        CellChange(g_kLastCellChangePosition, m_pReference->GetPlacement()->m_kOrientation,
                   g_pDataHandler->GetCurrentCell(), 0);
    }
    int iUnaware = 0;
    if (GetMovementBit(MOVEMENT_BIT_SNEAKING)
        && !GetProcessManager(g_pWorldController->m_pMobManager)->IsPlayerNoticed(&iUnaware)) {
        g_fSneakUseTime += g_pWorldController->GetDeltaTime();
        if (iUnaware && g_pWorldController->GetFloatGameSetting(GMST_fSneakUseDelay) < g_fSneakUseTime) {
            g_fSneakUseTime -= g_pWorldController->GetFloatGameSetting(GMST_fSneakUseDelay);
            Skill* pSkill = g_pDataHandler->GetNonDynamicData()->GetSkill(SKILL_SNEAK);
            int iSkill = pSkill->GetSkill();
            if (!GetFlagWerewolf()) {
                m_afSkillProgress[iSkill] += pSkill->GetProgressAction(0);
                if (m_afSkillProgress[iSkill] < 0.0f) m_afSkillProgress[iSkill] = 0.0f;
                ProgressSkillLevelIfRequirementsMet(iSkill);
            }
        }
        Element* pMenu = UI_FindMenu(g_idMenuMulti);
        if (pMenu) {
            Element* pIcon = pMenu->Get58(g_idMenuMulti_sneak_icon);
            if (pIcon && pIcon->m_bVisibleAtLastUpdate) return;
        }
        char* pcPath = g_kThreadSafeStringBuffer.Get();
        char* pcFound = g_kThreadSafeStringBuffer.Get();
        sprintf(pcPath, "%s\\k\\Stealth_Sneak.tga", g_szIconsDir);
        if (!ResolveAssetPath(pcPath, pcFound)) sprintf(pcFound, g_szDefaultIconFormat, g_szIconsDir);
        UI_SetMultiSneakIcon(pcFound);
    } else {
        UI_SetMultiSneakIcon(0);
        g_fSneakUseTime = 0.0f;
    }
}
