// MobilePlayer::SpendJailTime: the player serves the sentence.
#include <stdio.h>
#include <string.h>
#include <game/actor.h>
#include <game/attack_state.h>
#include <game/cell.h>
#include <game/class.h>
#include <game/data_handler.h>
#include <game/game_setting_ids.h>
#include <game/inventory_data.h>
#include <game/item_data.h>
#include <game/iterated_list.h>
#include <game/mobile.h>
#include <game/object.h>
#include <game/point_argument.h>
#include <game/reference.h>
#include <game/skill.h>
#include <game/statistic.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/util.h>
#include <game/water_controller.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

// TES3::cellChange takes its two points by value.
void CellChange(PointArgument kPosition, PointArgument kOrientation, Cell* pCell, int iUnknown);   // 0x0045cef0
void UpdateInventoryCharacterImage(int iForce);   // 0x005cd2a0
void UI_PassHour(bool bUpdateWeather);            // 0x006350b0
void UI_DestroyLoadingMenu();                     // 0x005deea0
extern UI_ID g_idMenuTimePass;                    // 0x007d7448

// Not in game_setting_ids.h: more names there change BodyPart::CreateNode and
// SpellEffectOpen.
static const int GMST_sNotifyMessage40 = 0x225;
static const int GMST_sNotifyMessage42 = 0x227;
static const int GMST_sNotifyMessage43 = 0x228;
static const int GMST_sNotifyMessage44 = 0x229;
static const int GMST_sInPrisonTitle = 0x243;

// Reference::GetPlacement, which is not inlined here.
struct PlacementSource {
    ReferencePlacement* GetPlacement();           // 0x0045e5c0
};

static inline void SetAnimState(ActionData& kData, int iState) { kData.m_ucAnimStateAttack = iState; }
static inline Reference* GetFirstPersonReferenceOf(MobilePlayer* pPlayer) { return pPlayer->m_pFirstPersonReference; }

// The fields that WakeUp resets.
static inline void EndRest(MobilePlayer* pPlayer) {
    pPlayer->m_iRestHoursRemaining = 0;
    pPlayer->m_bSleeping = false;
    pPlayer->m_bWaiting = false;
    pPlayer->m_cUnknown5BA = 0;
}

// ServeJailTime has set the sentence, as hours of rest. The player goes to the
// nearest prison marker and the hours pass under a loading bar. Stolen things
// go to the prison's chest, which is locked. Every day a random skill changes
// by a point: Security and Sneak go up, all others down.
void MobilePlayer::SpendJailTime() {   // 0x0056a620
    if (m_bSleeping && !UI_FindMenu(g_idMenuTimePass)) {
        m_bSleeping = false;
        m_iRestHoursRemaining = 0;
    }
    int iDays = 0;
    if (m_bInJail == true) iDays = m_iRestHoursRemaining / 24;
    m_iRestHoursRemaining = 0;
    char* pcMessage = g_kThreadSafeStringBuffer.GetSecondary();
    if (m_bInJail) {
        Reference* pMarker;
        Reference* pContainer;
        g_pDataHandler->GetClosestPrisonReferences(&pMarker, &pContainer);
        int iHours = iDays * 24;
        if (!m_bWaiting) m_bWaiting = true;
        CellChange(((PlacementSource*)pMarker)->GetPlacement()->m_kPosition,
            ((PlacementSource*)pMarker)->GetPlacement()->m_kOrientation, pMarker->GetCell(), 1);
        if (iHours) {
            IteratedList* pActors = g_pWorldController->m_pAllMobileActors;
            for (IteratedList::Node* pNode = pActors->GetFirst(); pNode; pNode = pActors->GetNext()) {
                MobileActor* pActor = (MobileActor*)pNode->m_pData;
                if (pActor->m_pReference && pActor != g_pWorldController->GetMobilePlayer()) pActor->RestoreStatistics();
            }
            float fHours = (float)iHours;
            UI_ShowLoadingMenu((const char*)g_pWorldController->GetGameSettingValue(GMST_sInPrisonTitle), fHours);
            int iLastPercent = 0;
            for (int i = 0; i < iHours; i++) {
                UI_PassHour(true);
                RestHour(false);
                int iPercent = (int)(i / fHours * 100.0f);
                if (iPercent != iLastPercent) {
                    iLastPercent = iPercent;
                    UI_UpdateLoadingMenu((float)iPercent);
                }
            }
            UI_UpdateLoadingMenu(100.0f);
            UI_DestroyLoadingMenu();
        }
        EndRest(g_pWorldController->GetMobilePlayer());
        g_pDataHandler->m_pWaterController->MarkDirty();
        if (pMarker) {
            IteratedList* pStacks = m_pNPCInstance->GetItemStacks();
            if (pContainer) {
                ((Actor*)pContainer->m_pBaseObject)->InitializeReference(pContainer);
                Actor* pChest = (Actor*)pContainer->m_pBaseObject;
                bool bUnequipped = false;
                for (IteratedList::Node* pNode = pStacks->GetFirst(); pNode; pNode = pStacks->GetNext()) {
                    if (!pNode) break;
                    ItemStack* pStack = (ItemStack*)pNode->m_pData;
                    if (pStack && ((PhysicalObject*)pStack->m_pObject)->GetStolenList()
                        && ((PhysicalObject*)pStack->m_pObject)->GetStolenList()->m_uiCount) {
                        int iCount = pStack->m_iCount;
                        InventoryTile* pTile;
                        while ((pTile = g_pWorldController->m_pInventoryData->FindTile(pStack->m_pObject)) != 0) {
                            bUnequipped = true;
                            m_pNPCInstance->UnequipItem(pStack->m_pObject, true, this, true, pTile->GetItemData());
                        }
                        if (pStack->m_pVariables) {
                            int iDataCount = pStack->m_pVariables->m_uiSize;
                            for (int i = 0; i < iDataCount; i++) {
                                ItemData* pItemData = pStack->m_pVariables->m_pData[i];
                                pChest->m_kInventory.AddItem(0, pStack->m_pObject, 1, false, &pItemData);
                                m_pNPCInstance->m_kInventory.RemoveItemCount(this, pStack->m_pObject, pItemData, 1, false);
                            }
                            if (iDataCount < iCount) {
                                pChest->m_kInventory.AddItem(0, pStack->m_pObject, pStack->m_iCount - iDataCount, false, 0);
                                m_pNPCInstance->m_kInventory.RemoveItemCount(this, pStack->m_pObject, 0, pStack->m_iCount - iDataCount, false);
                            }
                        } else {
                            pChest->m_kInventory.AddItem(0, pStack->m_pObject, pStack->m_iCount, false, 0);
                            m_pNPCInstance->m_kInventory.RemoveItemCount(this, pStack->m_pObject, 0, pStack->m_iCount, false);
                        }
                    }
                    LockData* pLock = pContainer->GetOrAddLockData();
                    pLock->m_iLevel = 50;
                    pLock->m_iLocked |= 1;
                }
                SetAnimState(m_kActionData, ATTACK_STATE_IDLE);
                m_kActionData.m_ucAnimGroupCurrentAction = 0xFF;
                m_kActionData.m_ucAnimGroupBlocking = 0xFF;
                m_kActionData.SetBlockingState(0);
                m_kActionData.SetAnimGroupStunEffect(0xFF);
                m_kActionData.SetPhysicalAttackType(0);
                m_uiActorFlags &= ~MOBILE_FLAG_SPELL_READIED;
                m_kActionData.m_fAttackSwing = 0.0f;
                m_kActionData.m_fSwingTimer = 0.0f;
                m_kActionData.m_fPhysicalDamage = 0.0f;
                UnreadyWeapon();
                m_bWeaponReady = false;
                m_bCastReady = false;
                if (bUnequipped) {
                    g_pWorldController->GetMobilePlayer()->m_pReference->UpdateBipedParts();
                    g_pWorldController->GetMobilePlayer()->GetReference()->GetSceneNode()->Update(0.0f, false, true);
                    g_pWorldController->GetMobilePlayer()->m_pFirstPersonReference->UpdateBipedParts();
                    GetFirstPersonReferenceOf(g_pWorldController->GetMobilePlayer())->GetSceneNode()->Update(0.0f, false, true);
                }
                pChest->OnCloseInventory(pContainer, 0);
                g_pWorldController->m_pInventoryData->ClearIcons(TILE_TYPE_INVENTORY);
                g_pWorldController->m_pInventoryData->AddInventoryItems(&m_pNPCInstance->m_kInventory, TILE_TYPE_INVENTORY);
                UI_UpdateInventoryTiles();
                UI_UpdateContainerContents(0);
            }
        }
        m_bInJail = false;
        bool bSkillsChanged = false;
        sprintf(pcMessage, "%s\n", (const char*)g_pWorldController->GetGameSettingValue(GMST_sNotifyMessage40));
        char* pcDays = g_kThreadSafeStringBuffer.GetTertiary();
        if (iDays <= 1) sprintf(pcDays, (const char*)g_pWorldController->GetGameSettingValue(GMST_sNotifyMessage42), iDays);
        else sprintf(pcDays, (const char*)g_pWorldController->GetGameSettingValue(GMST_sNotifyMessage43), iDays);
        IteratedList* pSkills = new IteratedList;
        for (int iDay = 0; iDay < iDays; iDay++) {
            int* piSkills = m_pNPCInstance->GetClass()->m_aiSkills;
            int iSkill = TES3_Rand(0) % SKILL_COUNT;
            Skill* pSkill = g_pDataHandler->m_pNonDynamicData->GetSkill(iSkill);
            int iAttribute = pSkill->m_iGoverningAttribute;
            if (!pSkills->Contains(pSkill)) pSkills->AddTail(pSkill);
            if (iSkill != SKILL_SECURITY && iSkill != SKILL_SNEAK) {
                GetSkillStatistic(iSkill)->ModSkillCapped(-1.0f, true, true);
            } else {
                GetSkillStatistic(iSkill)->ModSkillCapped(1.0f, true, true);
                for (int i = 0; i < 5; i++, piSkills += 2) {
                    if (pSkill->m_iSkill == piSkills[0] || pSkill->m_iSkill == piSkills[1]) {
                        m_iLevelUpProgress++;
                        m_aiLevelupPerAttributeCount[iAttribute]++;
                    }
                }
            }
        }
        char acLine[0x200];
        char acQuestion[0x1000];
        for (IteratedList::Node* pNode = pSkills->GetFirst(); pNode; pNode = pSkills->GetNext()) {
            Skill* pSkill = (Skill*)pNode->m_pData;
            float fSkill = GetSkillStatistic(pSkill->m_iSkill)->GetCurrent();
            char* pcSkill = g_kThreadSafeStringBuffer.Get();
            int iValue = (int)fSkill;
            if (pSkill->m_iSkill != SKILL_SECURITY && pSkill->m_iSkill != SKILL_SNEAK) {
                sprintf(pcSkill, (const char*)g_pWorldController->GetGameSettingValue(GMST_sNotifyMessage44),
                    (const char*)g_pWorldController->GetGameSettingValue(GMST_sSkillBlock + pSkill->m_iSkill), iValue);
                sprintf(acLine, "\n %s", pcSkill);
                strcat(pcDays, acLine);
                strcpy(acQuestion, pcDays);
                bSkillsChanged = true;
            } else {
                sprintf(pcSkill, (const char*)g_pWorldController->GetGameSettingValue(GMST_sNotifyMessage39),
                    (const char*)g_pWorldController->GetGameSettingValue(GMST_sSkillBlock + pSkill->m_iSkill), iValue);
                sprintf(acLine, "\n %s", pcSkill);
                strcat(pcDays, acLine);
                strcpy(acQuestion, pcDays);
                bSkillsChanged = true;
            }
        }
        UI_UpdateStatsPane();
        UpdateInventoryCharacterImage(0);
        if (bSkillsChanged) {
            UI_RequestMenuModeOn(g_idMenuMessage);
            g_pWorldController->m_abFlagUnknownDC[1] = true;
            UI_ShowQuestionBox(acQuestion, (const char*)g_pWorldController->GetGameSettingValue(GMST_sOK), 0);
        }
        delete pSkills;
    }
}
