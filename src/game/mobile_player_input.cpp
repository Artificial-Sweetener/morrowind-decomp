// Read the player's controls, apply movement and handle the action keys.
#include <list>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <game/actor.h>
#include <game/actor_animation_controller.h>
#include <game/anim_group.h>
#include <game/audio_controller.h>
#include <game/crime_event.h>
#include <game/data_handler.h>
#include <game/faction.h>
#include <game/game.h>
#include <game/game_setting_ids.h>
#include <game/global_variable.h>
#include <game/input_controller.h>
#include <game/item_data.h>
#include <game/magic.h>
#include <game/magic_instance.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/node_rotation.h>
#include <game/npc.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/skill.h>
#include <game/vector3.h>
#include <game/string_buffer.h>
#include <game/inventory_data.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern "C" __declspec(dllimport) unsigned long __stdcall timeGetTime();

extern bool g_bOptionJoystickXTurns;
extern bool g_bUnknown7D16DD; // invert vertical look
extern unsigned char g_ucJoystickLookLeftRight;
extern unsigned char g_ucJoystickLookUpDown;
extern int g_aiPendingQuickKeys[4];             // 0x007d5598: ACTION_QUICK_* or 0
void UI_UseQuickKey(int iAction);               // 0x006085c0
void UI_UsePendingQuickKeys();                  // 0x00608b30
void UI_SetMultiFillBar(int iCurrent, int iMax, float fRed, float fGreen, float fBlue);

enum {
    GMST_sToolBroken = 0x230,
    GMST_fVanityDelay = 0x3DA
};

static inline Object* GetItemOwner(ItemData* pData) {
    return (Object*)pData->m_pOwner;
}

static inline BaseObject* GetBaseNPC(NPCInstance* pInstance) {
    return (BaseObject*)pInstance->m_pNPC;
}

static inline ProcessManager* GetProcessManager(MobManager* pMobManager) {
    return pMobManager->m_pProcessManager;
}

static inline void ShowWerewolfRefusal() {
    char* pcMessage = g_kThreadSafeStringBuffer.Get();
    sprintf(pcMessage, "%s", (const char*)g_pWorldController->GetGameSettingValue(GMST_sWerewolfRefusal));
    UI_ShowMessageBox(pcMessage, 0, true);
}

static inline bool CanSwitchEquipment(MobilePlayer* pPlayer) {
    return !pPlayer->IsAttackingOrCasting() && pPlayer->IsNotKnockedDownOrOut()
        && pPlayer->m_aiEffectAttributes[EFFECT_ATTRIBUTE_PARALYZE] <= 0;
}

static inline PlayerAnimationController* GetPlayerAnimation(MobilePlayer* pPlayer) {
    return pPlayer->m_pPlayerAnimationController;
}

static inline int KeyTest(int iAction, int iTransition) {
    return g_pWorldController->m_pInputController->KeybindTest(iAction, iTransition);
}

static inline void SetTrespassKey(CrimeEvent& kCrime) {
    kCrime.m_strBountyKey = "trespass";
}

static inline NiMatrix3* LocalRotation(NiNode* pNode) {
    return (NiMatrix3*)&((NodeRotationView*)pNode)->m_pLocalRotation;
}

void MobilePlayer::UpdateCrosshairTarget() {
    bool bRun = m_bAlwaysRun;
    m_usPrevMovementFlags = m_usMovementFlags;
    bool bActive = false;
    ClearMovementFlags();
    if (m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DEAD
        || m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_DYING) return;

    int iX = g_pWorldController->m_pInputController->GetJoystickAxis(0, 1);
    int iY = g_pWorldController->m_pInputController->GetJoystickAxis(0, 2);
    if (g_bOptionJoystickXTurns) iX = 0;
    else if (iX > 0) g_pWorldController->m_pInputController->SimulateAction(ACTION_SLIDE_RIGHT);
    else if (iX < 0) g_pWorldController->m_pInputController->SimulateAction(ACTION_SLIDE_LEFT);

    int iAbsY = abs(iY);
    int iAbsX = abs(iX);
    if (iAbsY < iAbsX) {
        m_pPlayerAnimationController->m_fSpeedMultiplier = iAbsX * 0.02f;
    } else if (iY) {
        if (iY < 0) g_pWorldController->m_pInputController->SimulateAction(ACTION_FORWARD);
        else if (iY > 0) g_pWorldController->m_pInputController->SimulateAction(ACTION_BACK);
        m_pPlayerAnimationController->m_fSpeedMultiplier = iAbsY * 0.02f;
    } else {
        m_pPlayerAnimationController->m_fSpeedMultiplier = 1.0f;
    }
    if (m_pPlayerAnimationController->m_fSpeedMultiplier > 1.0f)
        m_pPlayerAnimationController->m_fSpeedMultiplier = 1.0f;
    if (iAbsX > 98 || iAbsY > 98)
        g_pWorldController->m_pInputController->SimulateAction(ACTION_RUN);

    if (!m_bControlsDisabled && KeyTest(ACTION_ALWAYS_RUN, KEY_DOWN_THIS_FRAME)) {
        m_bAlwaysRun = !m_bAlwaysRun;
        bActive = true;
    }
    if (!m_bControlsDisabled && KeyTest(ACTION_AUTO_RUN, KEY_DOWN_THIS_FRAME))
        m_bAutoRun = !m_bAutoRun;
    if (m_bAutoRun) {
        if (g_pWorldController->m_pInputController->KeybindTest(ACTION_FORWARD, KEY_DOWN_THIS_FRAME)
            || g_pWorldController->m_pInputController->KeybindTest(ACTION_BACK, KEY_DOWN_THIS_FRAME)
            || g_pWorldController->m_pInputController->KeybindTest(ACTION_FORWARD, KEY_IS_DOWN)
            || g_pWorldController->m_pInputController->KeybindTest(ACTION_BACK, KEY_IS_DOWN))
            m_bAutoRun = false;
        else g_pWorldController->m_pInputController->SimulateAction(ACTION_FORWARD);
    }
    if (!m_bControlsDisabled && !GetMovementBit(MOVEMENT_BIT_FLYING)
        && KeyTest(ACTION_RUN, KEY_IS_DOWN)) {
        bRun = !m_bAlwaysRun;
        bActive = true;
    }

    if (!m_bControlsDisabled && KeyTest(ACTION_NEXT_WEAPON, KEY_DOWN_THIS_FRAME)
        && CanSwitchEquipment(this)) {
        if (g_pWorldController->GetMobilePlayer()->GetFlagWerewolf()) ShowWerewolfRefusal();
        else {
            ReadyNextWeapon();
            bActive = true;
        }
    }
    if (!m_bControlsDisabled && KeyTest(ACTION_PREV_WEAPON, KEY_DOWN_THIS_FRAME)
        && CanSwitchEquipment(this)) {
        if (g_pWorldController->GetMobilePlayer()->GetFlagWerewolf()) ShowWerewolfRefusal();
        else {
            ReadyPreviousWeapon();
            bActive = true;
        }
    }
    if (!m_bControlsDisabled && KeyTest(ACTION_NEXT_SPELL, KEY_DOWN_THIS_FRAME)
        && CanSwitchEquipment(this)) {
        if (g_pWorldController->GetMobilePlayer()->GetFlagWerewolf()) ShowWerewolfRefusal();
        else {
            ReadyNextMagic();
            bActive = true;
        }
    }
    if (!m_bControlsDisabled && KeyTest(ACTION_PREV_SPELL, KEY_DOWN_THIS_FRAME)
        && CanSwitchEquipment(this)) {
        if (g_pWorldController->GetMobilePlayer()->GetFlagWerewolf()) ShowWerewolfRefusal();
        else {
            ReadyPreviousMagic();
            bActive = true;
        }
    }

    // Queue quick keys during attacks and knockdowns.
    if (g_pWorldController->m_pGvarCharGenState->m_fValue == -1.0f) {
        for (int iAction = ACTION_QUICK_1; iAction <= ACTION_QUICK_10; ++iAction) {
            if (!m_bControlsDisabled && KeyTest(iAction, KEY_DOWN_THIS_FRAME)) {
                if (g_pWorldController->GetMobilePlayer()->GetFlagWerewolf()) ShowWerewolfRefusal();
                else if (CanSwitchEquipment(this)) UI_UseQuickKey(iAction);
                else {
                    for (int i = 0; i < 4; ++i) {
                        if (!g_aiPendingQuickKeys[i]) {
                            g_aiPendingQuickKeys[i] = iAction;
                            break;
                        }
                    }
                }
            }
        }
    }
    if (!g_pWorldController->GetMobilePlayer()->GetFlagWerewolf()) UI_UsePendingQuickKeys();

    if (!m_bControlsDisabled && KeyTest(ACTION_FORWARD, KEY_IS_DOWN)) {
        if (!IsAttackingOrCasting() && !g_pWorldController->m_bUseBestAttack)
            m_kActionData.m_ucPhysicalAttackType = 3;
        m_usMovementFlags |= MOVEMENT_FORWARD;
    }
    if (!m_bControlsDisabled && KeyTest(ACTION_BACK, KEY_IS_DOWN)) {
        m_usMovementFlags |= MOVEMENT_BACK;
        if (!IsAttackingOrCasting() && !g_pWorldController->m_bUseBestAttack)
            m_kActionData.m_ucPhysicalAttackType = 3;
    }
    if (!m_bControlsDisabled && KeyTest(ACTION_SLIDE_LEFT, KEY_IS_DOWN)) {
        m_usMovementFlags |= MOVEMENT_LEFT;
        if (!IsAttackingOrCasting() && !g_pWorldController->m_bUseBestAttack) {
            if (m_kActionData.m_ucPhysicalAttackType == 3) m_kActionData.m_ucPhysicalAttackType = 2;
            else if (!m_kActionData.m_ucPhysicalAttackType) m_kActionData.m_ucPhysicalAttackType = 1;
        }
    }
    if (!m_bControlsDisabled && KeyTest(ACTION_SLIDE_RIGHT, KEY_IS_DOWN)) {
        m_usMovementFlags |= MOVEMENT_RIGHT;
        if (!IsAttackingOrCasting() && !g_pWorldController->m_bUseBestAttack) {
            if (m_kActionData.m_ucPhysicalAttackType == 3) m_kActionData.m_ucPhysicalAttackType = 2;
            else if (!m_kActionData.m_ucPhysicalAttackType) m_kActionData.m_ucPhysicalAttackType = 1;
        }
    }
    if ((m_usMovementFlags & MOVEMENT_ANY_DIRECTION) && !GetMovementBit(MOVEMENT_BIT_FLYING)) {
        if (bRun) m_usMovementFlags |= MOVEMENT_RUNNING;
        else m_usMovementFlags |= MOVEMENT_WALKING;
    }
    if (!IsAttackingOrCasting()) {
        if (g_aiAnimGroupAttackKind[GetReadiedWeaponAnimationGroup()] == ATTACK_KIND_PROJECTILE)
            m_kActionData.m_ucPhysicalAttackType = 4;
        else if (!m_kActionData.m_ucPhysicalAttackType) m_kActionData.m_ucPhysicalAttackType = 2;
    }

    Reference* pRef = m_pReference;
    NiNode* pNode = pRef->m_spSceneNode;
    int iTurn = g_pWorldController->m_pInputController->GetMouseMovement(1);
    int iLook = g_pWorldController->m_pInputController->GetMouseMovement(2);
    iTurn += (int)(g_pWorldController->m_pInputController->GetJoystickAxis(0, (signed char)g_ucJoystickLookLeftRight) * 0.2f);
    iLook += (int)(g_pWorldController->m_pInputController->GetJoystickAxis(0, (signed char)g_ucJoystickLookUpDown) * 0.2f);
    if (g_bOptionJoystickXTurns) {
        iTurn += (int)(g_pWorldController->m_pInputController->GetJoystickAxis(0, 1) * 0.2f);
        if (GetMovementBit(MOVEMENT_BIT_RIGHT)) {
            iTurn += (int)(g_pWorldController->GetDeltaTime() * g_pWorldController->m_fMouseSensitivity * 50000.0f);
            m_usMovementFlags &= ~MOVEMENT_RIGHT;
        }
        if (GetMovementBit(MOVEMENT_BIT_LEFT)) {
            iTurn += (int)(g_pWorldController->GetDeltaTime() * g_pWorldController->m_fMouseSensitivity * -50000.0f);
            m_usMovementFlags &= ~MOVEMENT_LEFT;
        }
    }
    int iAttackState = m_kActionData.m_ucAnimStateAttack;
    switch (iAttackState) {
    case ATTACK_STATE_READY:
        if (m_kActionData.m_ucAnimGroupCurrentAction != ANIM_GROUP_KNOCK_OUT
            && m_kActionData.m_ucAnimGroupCurrentAction != ANIM_GROUP_KNOCK_DOWN) break;
    case ATTACK_STATE_KNOCKED_DOWN:
    case ATTACK_STATE_KNOCKED_OUT:
        m_kActionData.SetPhysicalAttackType(0);
        m_usMovementFlags &= 0x7FF;
        iTurn = 0;
        SetActorFlag8(false);
        break;
    }

    NiMatrix3 kRotation = GetPlayerAnimation(this)->ActorAnimationController::GetRotation();
    NiMatrix3 kPitch(GetPlayerAnimation(this)->m_kUnknown70);
    if (!m_bMouseLookDisabled && !KeyTest(ACTION_TOGGLE_POV, KEY_IS_DOWN)) {
        // Both rotations use the same output matrix for their products.
        NiMatrix3 kProduct;
        if (iTurn) {
            NiMatrix3 kTurn;
            float fTurn = iTurn * g_pWorldController->m_fHorzSensitivity;
            if (m_pPlayerAnimationController->m_fSpeedMultiplier == 1.0f || (float)fabs(fTurn) > 0.096f
                || (m_usPrevMovementFlags & (MOVEMENT_TURN_LEFT | MOVEMENT_TURN_RIGHT))) {
                if (fTurn < 0.0f) m_usMovementFlags |= MOVEMENT_TURN_LEFT;
                else if (fTurn > 0.0f) m_usMovementFlags |= MOVEMENT_TURN_RIGHT;
                if (!(m_usMovementFlags & MOVEMENT_ANY_DIRECTION) && m_pPlayerAnimationController->m_fSpeedMultiplier == 1.0f) {
                    m_pPlayerAnimationController->m_fSpeedMultiplier = (float)fabs(fTurn) * 10.416667f;
                    if (m_pPlayerAnimationController->m_fSpeedMultiplier >= 1.5f)
                        m_pPlayerAnimationController->m_fSpeedMultiplier = 1.5f;
                }
            }
            kTurn.MakeZRotation(fTurn);
            kRotation = *kTurn.Multiply(&kProduct, kRotation);
            LocalRotation(pNode)->Assign(kRotation);
            GetPlayerAnimation(this)->m_kRotation = kRotation;
        }
        if (iLook) {
            NiMatrix3 kLook;
            if (g_bUnknown7D16DD) iLook = -iLook;
            float fLook = iLook * g_pWorldController->m_fMouseSensitivity;
            kLook.MakeXRotation(fLook);
            kPitch = *kPitch.Multiply(&kProduct, kLook);
            if (kPitch.GetEntry(2, 2) < 0.0f) {
                kLook.MakeXRotation(-fLook);
                kPitch = *kPitch.Multiply(&kProduct, kLook);
            }
            m_pPlayerAnimationController->SetUnknown70(kPitch);
            m_pReference->GetAttachedAnimationData()->SetSpineAngle(kPitch.GetEntry(2, 1));
            m_pFirstPersonReference->GetAttachedAnimationData()->SetSpineAngle(0.0f);
        }
        GetPlayerAnimation(this)->VirtualSlot0C();
    }
    NiMatrix3 kCombined = kRotation * kPitch;
    ReferencePlacement* pPlacement = m_pReference->GetPlacement();
    float fX, fY, fZ;
    kCombined.ToEulerAnglesXYZ(fX, fY, fZ);
    pPlacement->m_kOrientation.z = fZ;
    m_pReference->SetAttachedOrientation(pPlacement->m_kOrientation);

    if (!m_bControlsDisabled && !m_bAttackDisabled && !IsAttackingOrCasting()
        && KeyTest(ACTION_READY_ITEM, KEY_DOWN_THIS_FRAME)) {
        if (m_bCastReady) m_bCastReady = false;
        m_bWeaponReady = !m_bWeaponReady;
        if (!m_bWeaponReady && m_pReadiedWeapon) {
            g_pWorldController->PlayItemUpDownSound(m_pReadiedWeapon->m_pObject, 1, 0);
        } else if (GetFlagWerewolf() && m_bWeaponReady && !m_pReadiedWeapon) {
            char acSound[36];
            sprintf(acSound, "WolfEquip%d", rand() % 5 + 1);
            g_pDataHandler->AddSoundById(acSound, m_pReference, 0,
                g_pWorldController->m_pAudioController->m_ucVolumeMaster
                * g_pWorldController->m_pAudioController->m_ucVolumeEffects / 250, 1.0f, 0);
        }
        bActive = true;
    }
    if (!m_bControlsDisabled && !m_bMagicDisabled && !IsAttackingOrCasting()
        && KeyTest(ACTION_READY_MAGIC, KEY_DOWN_THIS_FRAME)
        && (m_kCurrentSpell.m_ucSourceType || GetFlagSpellReadied())) {
        if (g_pWorldController->GetMobilePlayer()->GetFlagWerewolf()) ShowWerewolfRefusal();
        else {
            if (m_bWeaponReady) m_bWeaponReady = false;
            m_bCastReady = !m_bCastReady;
            bActive = true;
        }
    }

    if (m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_IDLE) {
        if (GetFlagWeaponDrawn() && !m_bWeaponReady) m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_UNREADYING_WEAPON;
        else if (!GetFlagWeaponDrawn() && m_bWeaponReady) {
            if (GetFlagSpellReadied()) m_bCastReady = false;
            else m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_READYING_WEAPON;
        }
    }
    if (m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_IDLE) {
        if (GetFlagSpellReadied() && !m_bCastReady) m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_UNREADYING_MAGIC;
        else if (!GetFlagSpellReadied() && m_bCastReady) m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_READYING_MAGIC;
    }

    if (!m_bControlsDisabled && !GetMovementBit(MOVEMENT_BIT_FLYING) && !GetMovementSwimming()
        && IsNotKnockedDownOrOut()
        && (KeyTest(ACTION_CROUCH, KEY_DOWN_THIS_FRAME)
            || KeyTest(ACTION_CROUCH, KEY_IS_DOWN))) {
        bActive = true;
        m_usMovementFlags &= ~MOVEMENT_RUNNING;
        m_usMovementFlags |= MOVEMENT_WALKING | MOVEMENT_SNEAKING;
    }

    if (!m_bControlsDisabled && !IsAttackingOrCasting()
        && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_READY
        && !IsKnockedDown() && !IsKnockedOut()) {
        if (GetFlagSpellReadied() && KeyTest(ACTION_USE, KEY_DOWN_THIS_FRAME)) {
            bActive = true;
            switch (m_kCurrentSpell.m_ucSourceType) {
            case MAGIC_SOURCE_ALCHEMY:
                if (m_kCurrentEnchantedItem.m_pObject)
                    g_pWorldController->m_pMagicInstanceController->ActivateSpell(m_pReference,
                        &m_kCurrentEnchantedItem, &m_kCurrentSpell);
                break;
            case MAGIC_SOURCE_ENCHANTMENT: {
                EquipmentStack* pItem = &m_kCurrentEnchantedItem;
                if (pItem && pItem->m_pObject) {
                    if (pItem->m_pObject->GetEnchantment()->m_ucCastType != ENCHANTMENT_CAST_ON_STRIKE) {
                        g_pWorldController->m_pMagicInstanceController->ActivateSpell(m_pReference, pItem, &m_kCurrentSpell);
                        if (pItem->m_pObject->GetEnchantment()->m_ucCastType)
                            g_pWorldController->RechargerAddItem((Object*)pItem->m_pObject,
                                m_kCurrentSpell.m_pEnchantment, m_kCurrentEnchantedItem.m_pItemData);
                    }
                    if (!pItem->m_pObject->GetEnchantment()->m_ucCastType) {
                        SetCurrentMagicFromSourceCombo(0, MAGIC_SOURCE_SPELL);
                        m_bCastReady = false;
                        UI_DeselectMagic();
                    }
                }
                break;
            }
            case MAGIC_SOURCE_SPELL:
                if (!g_pWorldController->m_pMagicInstanceController->ActivateSpell(GetReference(), 0, &m_kCurrentSpell))
                    goto afterAttack;
                break;
            }
            GetPlayerAnimation(this)->StartCastAnimation();
            m_fArmFollowTimer = 2.0f;
        } else if (GetFlagWeaponDrawn() && (KeyTest(ACTION_USE, KEY_DOWN_THIS_FRAME)
            || KeyTest(ACTION_USE, KEY_IS_DOWN))) {
            bActive = true;
            if (m_pReadiedWeapon) {
                switch (m_pReadiedWeapon->m_pObject->m_kObjectType.Get()) {
                case OBJECT_TYPE_PROBE:
                case OBJECT_TYPE_LOCKPICK:
                    if (g_pGame->m_pTooltipTarget && g_pGame->m_pTooltipTarget->CanUseLockTool(
                        m_pReadiedWeapon->m_pObject, m_pReadiedWeapon->m_pItemData)) {
                        g_pWorldController->GetMobilePlayer()->RemoveInvisibility();
                        Reference* pTarget = g_pGame->m_pTooltipTarget;
                        pTarget->UseLockTool(this, m_pReadiedWeapon->m_pObject, m_pReadiedWeapon->m_pItemData);
                        ItemData* pData = pTarget->GetAttachedItemData();
                        if (pData && pData->m_pOwner) {
                            NPCInstance* pPlayerBase = (NPCInstance*)GetActorBase();
                            bool bTrespass = false;
                            if (((BaseObject*)pData->m_pOwner)->m_kObjectType.Get() == OBJECT_TYPE_NPC
                                && pData->m_pOwner != GetBaseNPC(pPlayerBase)) {
                                GlobalVariable* pPermission = (GlobalVariable*)pData->m_pRequirement;
                                if (!pPermission || pPermission->m_fValue == 0.0f) bTrespass = true;
                            } else if (((BaseObject*)pData->m_pOwner)->m_kObjectType.Get() == OBJECT_TYPE_FACTION) {
                                Faction* pFaction = (Faction*)pData->m_pOwner;
                                if (!pFaction || !pFaction->GetPlayerJoined()
                                    || (int)pData->m_pRequirement > pFaction->GetEffectivePlayerRank()) bTrespass = true;
                            }
                            if (bTrespass) {
                                CrimeEvent kCrime;
                                kCrime.m_pCriminal = this;
                                kCrime.m_fTimestamp = (float)timeGetTime();
                                kCrime.m_iType = CRIME_TYPE_TRESPASS;
                                *(NiPoint3*)kCrime.m_afPosition = *GetReferencePosition();
                                SetTrespassKey(kCrime);
                                kCrime.m_pVictim = this;
                                if (((BaseObject*)pData->m_pOwner)->m_kObjectType.Get() == OBJECT_TYPE_FACTION)
                                    kCrime.m_pVictimFaction = (Faction*)pData->m_pOwner;
                                else if (pData->m_pOwner)
                                    kCrime.m_pVictimFaction = GetItemOwner(pData)->GetFaction();
                                if (GetProcessManager(g_pWorldController->m_pMobManager)->DetectPresence(kCrime.m_pCriminal, true))
                                    GetProcessManager(g_pWorldController->m_pMobManager)->CheckAlarmRadius(kCrime.m_pVictim, kCrime.m_pWitnesses);
                                if (kCrime.m_pWitnesses->m_uiCount) AsStdList(m_kCommittedCrimes).push_back(kCrime);
                            }
                        }
                        if (m_pReadiedWeapon->m_pItemData && !m_pReadiedWeapon->m_pItemData->m_iCondition) {
                            char* pcMessage = g_kThreadSafeStringBuffer.Get();
                            BaseObject* pTool = m_pReadiedWeapon->m_pObject;
                            InventoryTile* pTile = g_pWorldController->m_pInventoryData->FindTile(pTool);
                            g_pWorldController->m_pInventoryData->RemoveTile(pTile, false);
                            m_pNPCInstance->m_kInventory.RemoveItemCount(this, m_pReadiedWeapon->m_pObject,
                                m_pReadiedWeapon->m_pItemData, 1, false);
                            ((Actor*)m_pReference->m_pBaseObject)->UnequipItem(m_pReadiedWeapon->m_pObject,
                                true, this, true, m_pReadiedWeapon->m_pItemData);
                            UnreadyWeapon();
                            m_pReadiedWeapon = 0;
                            m_uiActorFlags &= ~MOBILE_FLAG_WEAPON_DRAWN;
                            UI_SetCurrentMagicIcon(0);
                            UI_SetMultiFillBar(1, 1, 1.0f, 0.5f, 0.5f);
                            sprintf(pcMessage, (const char*)g_pWorldController->GetGameSettingValue(GMST_sToolBroken),
                                pTool->GetName());
                            UI_ShowMessageBox(pcMessage, 0, true);
                        }
                    }
                    m_kActionData.m_ucAnimStateAttack = ATTACK_STATE_PICKING_PROBING;
                    break;
                case OBJECT_TYPE_WEAPON:
                case OBJECT_TYPE_AMMO:
                    if (m_kActionData.m_ucPhysicalAttackType == 4 && !HasUsableAmmo()) break;
                    if (g_pWorldController->m_bUseBestAttack && m_kActionData.m_ucPhysicalAttackType != 4)
                        m_kActionData.m_ucPhysicalAttackType = GetBestAttackType();
                    GetPlayerAnimation(this)->StartAttackAnimation(0.0f);
                    m_fArmFollowTimer = 2.0f;
                    break;
                }
            } else {
                if (m_kActionData.m_ucPhysicalAttackType == 4 && !HasUsableAmmo()) goto afterAttack;
                if (g_pWorldController->m_bUseBestAttack && m_kActionData.m_ucPhysicalAttackType != 4)
                    m_kActionData.m_ucPhysicalAttackType = GetBestAttackType();
                GetPlayerAnimation(this)->StartAttackAnimation(0.0f);
                m_fArmFollowTimer = 2.0f;
            }
        } else m_kActionData.m_ucPhysicalAttackType = 0;
    } else if (m_kActionData.m_ucAnimStateAttack == ATTACK_STATE_SWING_UP) {
        if (!KeyTest(ACTION_USE, KEY_UP_THIS_FRAME)
            && KeyTest(ACTION_USE, KEY_IS_DOWN)) {
            if (!GetTargetActorList()->m_uiCount) StopPlayerCombat();
            GetPlayerAnimation(this)->UpdateAttackSwing(false);
        } else {
            bActive = true;
            GetPlayerAnimation(this)->ReleaseAttackSwing();
        }
    }

afterAttack:
    if (!GetMovementBit(MOVEMENT_BIT_SNEAKING) && !GetMovementBit(MOVEMENT_BIT_JUMPING)
        && !GetMovementBit(MOVEMENT_BIT_FLYING) && !GetMovementSwimming()
        && !m_bJumpingDisabled && !m_bControlsDisabled
        && KeyTest(ACTION_JUMP, KEY_DOWN_THIS_FRAME)) {
        bActive = true;
        GetPlayerAnimation(this)->m_iShouldJump = 1;
    }

    if (GetMovementBit(MOVEMENT_BIT_RUNNING)) {
        Skill* pSkill = g_pDataHandler->m_pNonDynamicData->GetSkill(SKILL_ATHLETICS);
        if (!GetFlagWerewolf()) {
            m_afSkillProgress[SKILL_ATHLETICS] += pSkill->m_afProgressActions[0] * g_pWorldController->m_fDeltaTime;
            if (m_afSkillProgress[SKILL_ATHLETICS] < 0.0f) m_afSkillProgress[SKILL_ATHLETICS] = 0.0f;
            ProgressSkillLevelIfRequirementsMet(SKILL_ATHLETICS);
        }
    }
    if (GetMovementSwimming() && (m_usMovementFlags & MOVEMENT_ANY_DIRECTION)) {
        Skill* pSkill = g_pDataHandler->m_pNonDynamicData->GetSkill(SKILL_ATHLETICS);
        if (!GetFlagWerewolf()) {
            m_afSkillProgress[SKILL_ATHLETICS] += pSkill->m_afProgressActions[1] * g_pWorldController->m_fDeltaTime;
            if (m_afSkillProgress[SKILL_ATHLETICS] < 0.0f) m_afSkillProgress[SKILL_ATHLETICS] = 0.0f;
            ProgressSkillLevelIfRequirementsMet(SKILL_ATHLETICS);
        }
    }
    if (!m_bControlsDisabled && KeyTest(ACTION_TOGGLE_POV, KEY_DOWN_THIS_FRAME))
        bActive = true;
    if (!(m_usMovementFlags & MOVEMENT_ANY_DIRECTION) && !m_bVanityDisabled && !iTurn && !iLook
        && !bActive && !m_bControlsDisabled && !g_pDataHandler->m_bCellTestRunning) {
        if (!GetPlayerAnimation(this)->m_iVanityCameraEnabled) {
            // The idle timer occupies the four bytes at +0x688 and counts seconds as a float.
            float& fInactivity = *(float*)&m_iInactivityTime;
            fInactivity += g_pWorldController->m_fDeltaTime;
            if (g_pWorldController->GetFloatGameSetting(GMST_fVanityDelay) <= fInactivity)
                GetPlayerAnimation(this)->SetVanityCameraState(1);
        }
    } else {
        m_iInactivityTime = 0;
        if (GetPlayerAnimation(this)->m_iVanityCameraEnabled == 1)
            GetPlayerAnimation(this)->SetVanityCameraState(0);
    }
}
