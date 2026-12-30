// Taking an item from the contents window, including the pickpocket path.
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string.h>
#include <game/actor.h>
#include <game/animation_data.h>
#include <game/armor.h>
#include <game/attack_state.h>
#include <game/crime_event.h>
#include <game/data_handler.h>
#include <game/faction.h>
#include <game/global_variable.h>
#include <game/inventory_data.h>
#include <game/inventory_gold.h>
#include <game/item_data.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/script.h>
#include <game/skill.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>
#include <ni/NiPoint3.h>

extern UI_ID g_idMenuContents_Actor;
extern UI_ID g_idMenuContents_Thing;
extern UI_ID g_idMenuContents_scrollpane;
extern UI_ID g_idMenuContents_PickPocket;
extern UI_ID g_idMenuContents_ObjectRefr;
extern UI_ID g_idMenuContents_ObjectContainer;
extern UI_ID g_idMenuContents_count;
extern UI_ID g_idMenuContents_totalweight;
extern UI_ID g_idMenuInventory_extra;
extern bool g_bUnknown7D3178;
extern int g_iContentsStolenValue;            // 0x007d317c
extern bool g_bContentsUpdateRequested;       // 0x007d3180
extern float g_fUnknown7D3184;
extern float g_fCompanionValue;

void UI_ShowCountMenu(const char* pcName, float fCount, InventoryTile* pTile, Element* pElement,
                      int iUseStackLimit, int iEquip);
void UI_AttachTileToCursor(InventoryTile* pTile, int iTileType);
void UI_RequestClearHelpMenu();
void UI_UpdateContentsEncumbrance();
void UI_UpdateContentsMenuTiles();   // 0x005b67e0

static inline int GetTileValue(InventoryTile* pTile) {
    return pTile->GetItem()->GetValue() * pTile->GetCount();
}

static inline ProcessManager* GetProcessManager(MobManager* pManager) { return pManager->m_pProcessManager; }

static __forceinline MobileActor* ContentsActor(Element* pMenu) {
    PropertyKey kActor = *(PropertyKey*)&g_idMenuContents_Actor;
    return (MobileActor*)pMenu->GetProperty(kActor, 8, 0, 0).m_pPointer;
}

static __forceinline Actor* ContentsObject(Element* pMenu) {
    PropertyKey kObject = *(PropertyKey*)&g_idMenuContents_ObjectContainer;
    return (Actor*)pMenu->GetProperty(kObject, 8, 0, 0).m_pPointer;
}

static __forceinline Reference* ContentsReference(Element* pMenu) {
    PropertyKey kReference = *(PropertyKey*)&g_idMenuContents_ObjectRefr;
    return (Reference*)pMenu->GetProperty(kReference, 8, 0, 0).m_pPointer;
}

static __forceinline Inventory* ContentsInventory(Element* pMenu) {
    PropertyKey kInventory;
    kInventory.m_id = g_idMenuContents_Container;
    return (Inventory*)pMenu->GetProperty(kInventory, 8, 0, 0).m_pPointer;
}

static __forceinline void RemoveSingleTile(Element* pMenu, InventoryTile*& pTile) {
    ContentsInventory(pMenu)->RemoveItemCount(ContentsActor(pMenu), pTile->GetItem(), pTile->GetItemData(),
                                              pTile->GetCount(), true);
}

static __forceinline void UpdateRemainingCount(InventoryTile*& pRest, Element* pElement, char* pcBuffer) {
    Element* pMenu = UI_FindMenu(g_idMenuContents);
    pMenu->TimingUpdate();
    Element* pCount = pElement->Get58(g_idMenuContents_count);
    if (pRest && pRest->m_iCount > 1) {
        sprintf(pcBuffer, "%d", pRest->m_iCount);
        pCount->SetTextString(std::string(pcBuffer));
    } else if (pCount) {
        delete pCount;
    }
    pMenu->PerformLayout(true);
}

// The pickpocket path updates the label after unequipping the item.
static inline void FinishPickpocketRemoval(bool bSplit, InventoryTile*& pRest, InventoryTile* pTile,
                                           Element* pMenu, Element* pElement, char* pcBuffer) {
    if (bSplit) {
        if (pRest != pTile && pRest) {
            Element* pContents = UI_FindMenu(g_idMenuContents);
            pContents->TimingUpdate();
            Element* pCount = pElement->Get58(g_idMenuContents_count);
            if (pRest && pRest->m_iCount > 1) {
                sprintf(pcBuffer, "%d", pRest->m_iCount);
                pCount->SetTextString(std::string(pcBuffer));
            } else {
                delete pCount;
            }
            pContents->PerformLayout(true);
        } else {
            g_bContentsUpdateRequested = true;
        }
    } else {
        int iCount = pTile->m_iCount;
        ContentsInventory(pMenu)->RemoveItemCount(ContentsActor(pMenu), pTile->GetItem(), pTile->GetItemData(),
                                                  iCount, true);
        g_bContentsUpdateRequested = true;
    }
}

static __forceinline void AddToPlayer(InventoryTile* pTile) {
    int iCount = pTile->m_iCount;
    BaseObject* pItem = pTile->m_pItem;
    Actor* pPlayer = g_pWorldController->GetMobilePlayer()->GetNPCInstance();
    pPlayer->m_kInventory.AddItem(g_pWorldController->GetMobilePlayer(), pItem, iCount, false, &pTile->m_pItemData);
}

static __forceinline void UpdateTileSource(InventoryTile* pTile) {
    InventoryTileSource* pSource = (InventoryTileSource*)pTile->m_pUnknown08->GetFirst()->m_pData;
    pSource->m_pOwnerInventory = &g_pWorldController->GetMobilePlayer()->GetNPCInstance()->m_kInventory;
}

static __forceinline bool IsActorObject(Actor* pObject) {
    int iType = pObject->m_kObjectType.Get();
    return iType == OBJECT_TYPE_CREATURE || iType == OBJECT_TYPE_NPC;
}

// 0x005b4d70
InventoryTile* UI_MoveContentsTile(InventoryTile* pInput, int iCount, Element* pElement, int iTakeAll) {
    Element* pMenu = UI_FindMenu(g_idMenuContents);
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    MobileActor* pActor = ContentsActor(pMenu);
    if (pInput && pMenu) {
        PropertyKey kThing = *(PropertyKey*)&g_idMenuContents_Thing;
        InventoryTile* pTile = (InventoryTile*)pElement->GetProperty(kThing, 8, 0, 0).m_pPointer;
        pElement = pTile->m_pElement;
        Element* pScroll = pMenu->Get58(g_idMenuContents_scrollpane);
        Element* pFrame = UI_GetScrollPaneFrame(pScroll);
        Element* pPane = WidgetScrollPane_GetContentPane(pScroll);
        if (pElement == pFrame || pElement == pPane) return pTile;

        InventoryTile* pRest = pTile;
        bool bSplit = false;
        int iAmount = iCount;
        bool bStolen = false;
        PropertyKey kPickPocket = *(PropertyKey*)&g_idMenuContents_PickPocket;
        int iPickPocket = pMenu->GetProperty(kPickPocket, 1, 0, 0).m_iInteger;
        Reference* pReference = ContentsReference(pMenu);
        if (!iCount) {
            if (pTile->m_iCount > 1) {
                UI_ShowCountMenu(pTile->m_pItem->GetName(), (float)pTile->GetCount(), pTile, pElement, 1, iCount);
                return 0;
            }
            iCount = 1;
        }
        if (!(unsigned char)iTakeAll)
            g_pWorldController->PlayItemUpDownSound(pTile->GetItem(), 0, 0);
        if (pTile->GetItemData() && IsItemDataStackable(pTile->GetItemData(), pTile->GetItem(), false)) {
            ItemData* pData = pTile->m_pItemData;
            BaseObject* pItem = pTile->m_pItem;
            ContentsInventory(pMenu)->DeleteItemData(pItem, pData);
            pTile->m_pItemData = 0;
            if (pTile->m_pElement) {
                PropertyValue kExtra;
                kExtra.m_iInteger = UI_PROPERTY_NULL;
                pTile->m_pElement->SetProperty(g_idMenuInventory_extra, kExtra, 0x10);
            }
        }
        if (pTile->GetItemData() && pTile->GetItemData()->m_pScript) {
            int iIndex;
            if (((Script*)pTile->GetItemData()->m_pScript)->GetLocalVarIndexAndType("OnPCAdd", &iIndex) == 's')
                pTile->GetItemData()->m_pVariables->m_psShortValues[iIndex] = 1;
        }

        if (!iPickPocket) {
            ItemData* pOwnerData = ContentsReference(pMenu)->GetAttachedItemData();
            ItemData* pItemData = pTile->GetItemData();
            if (pOwnerData) {
                if (pOwnerData->m_pOwner) {
                    bStolen = true;
                    NPCInstance* pPlayer = (NPCInstance*)g_pWorldController->GetMobilePlayer()->GetActorBase();
                    if (((BaseObject*)pOwnerData->m_pOwner)->m_kObjectType.Get() == OBJECT_TYPE_NPC &&
                        pOwnerData->m_pOwner != pPlayer->m_pNPC) {
                        GlobalVariable* pPermission = (GlobalVariable*)pOwnerData->m_pRequirement;
                        if (pPermission && pPermission->m_fValue != 0.0f) bStolen = false;
                    } else if (((BaseObject*)pOwnerData->m_pOwner)->m_kObjectType.Get() == OBJECT_TYPE_FACTION) {
                        Faction* pFaction = (Faction*)pOwnerData->m_pOwner;
                        if (pFaction && pFaction->GetPlayerJoined() &&
                            (int)pOwnerData->m_pRequirement <= pFaction->GetEffectivePlayerRank()) bStolen = false;
                    }
                }
            } else if (pItemData && pItemData->m_pOwner) {
                bStolen = true;
                if (((BaseObject*)pItemData->m_pOwner)->m_kObjectType.Get() == OBJECT_TYPE_NPC) {
                    GlobalVariable* pPermission = (GlobalVariable*)pItemData->m_pRequirement;
                    if (pPermission && pPermission->m_fValue != 0.0f) bStolen = false;
                } else {
                    Faction* pFaction = (Faction*)pItemData->m_pOwner;
                    if (pFaction && pFaction->GetPlayerJoined() &&
                        (int)pItemData->m_pRequirement <= pFaction->GetEffectivePlayerRank()) bStolen = false;
                }
            }
            bool bGold = false;
            bool bUnequipped = false;
            for (int i = 0; i < 5 && !bGold; i++) {
                if (pTile->m_pItem == g_akGoldPiles[i].m_pObject) bGold = true;
            }
            UI_UpdateEncumbrance();
            if (pActor) {
                char* pcID = g_kThreadSafeStringBuffer.Get();
                sprintf(pcID, "%s", pTile->m_pItem->GetObjectID());
                Reference* pContainer = ContentsReference(pMenu);
                int iIndex;
                if (pContainer->GetItemDataScript() &&
                    ((Script*)pContainer->GetItemDataScript())->GetLocalVarIndexAndType("minimumprofit", &iIndex) == 'f') {
                    if (!strnicmp(pcID, "Gold_", 5)) g_fCompanionValue -= (unsigned int)iCount;
                    else g_fCompanionValue -= (unsigned int)(pTile->m_pItem->GetValue() * iCount);
                }
                if (g_fUnknown7D3184 != 0.0f) UI_UpdateContentsEncumbrance();
            }
            if (IsActorObject(ContentsObject(pMenu))) {
                Actor* pContainer = ContentsObject(pMenu);
                EquipmentStack* pStack = pContainer->UnequipItem(pTile->GetItem(), false, pActor, true,
                                                                 pTile->GetItemData());
                if (pStack && !(unsigned char)iTakeAll) {
                    delete pStack;
                    bUnequipped = true;
                }
            }
            if (pTile->m_iCount > 1) {
                pTile = g_pWorldController->m_pInventoryData->SplitTile(&pRest, iAmount);
                if (pRest != pTile && pRest) UpdateRemainingCount(pRest, pElement, pcBuffer);
                else g_bContentsUpdateRequested = true;
            } else {
                RemoveSingleTile(pMenu, pTile);
                g_bContentsUpdateRequested = true;
            }
            PropertyKey kWeight = *(PropertyKey*)&g_idMenuContents_totalweight;
            float fWeight = pMenu->GetProperty(kWeight, 2, 0, 0).m_fFloat;
            PropertyValue kValue;
            fWeight -= pTile->GetItem()->GetWeight();
            kValue.m_fFloat = fWeight;
            pMenu->SetProperty(g_idMenuContents_totalweight, kValue, 2);
            int iType = pReference->m_pBaseObject->m_kObjectType.Get();
            if (iType != OBJECT_TYPE_CREATURE) {
                if (iType == OBJECT_TYPE_NPC && bUnequipped && !(unsigned char)iTakeAll) {
                    ContentsObject(pMenu)->UnequipAllItems(ContentsActor(pMenu));
                    ContentsActor(pMenu)->m_uiActorFlags &= ~MOBILE_FLAG_WEAPON_DRAWN;
                    ContentsObject(pMenu)->ReevaluateEquipment();
                }
            } else {
                int iItemType = pTile->GetItem()->m_kObjectType.Get();
                switch (iItemType) {
                case OBJECT_TYPE_ARMOR:
                    if (((Armor*)pTile->m_pItem)->m_iSlot == ARMOR_SLOT_SHIELD) pReference->UpdateShield();
                    break;
                case OBJECT_TYPE_WEAPON:
                    pReference->DetachWeaponNodes(true);
                    break;
                }
            }
            AnimationData* pAnimation = pReference->GetAttachedAnimationData();
            if (pAnimation) pAnimation->UpdatePose(false);
            pTile->m_iTileType = TILE_TYPE_UNKNOWN_10;
            if (!bStolen) {
                if (pTile->m_pItemData) {
                    // Both ownership writes reload the tile's item data.
                    pTile->m_pItemData->m_pOwner = 0;
                    pTile->m_pItemData->m_pOwner = 0;
                }
            } else {
                if (pTile->m_cUnknown14 && !bGold) {
                    if (((PhysicalObject*)pOwnerData->m_pOwner)->m_kObjectType.Get() == OBJECT_TYPE_FACTION ||
                        !((PhysicalObject*)pOwnerData->m_pOwner)->GetMobile() ||
                        ((MobileActor*)((PhysicalObject*)pOwnerData->m_pOwner)->GetMobile())
                                ->m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DEAD)
                        ((PhysicalObject*)pTile->m_pItem)->AddStolenFlag((PhysicalObject*)pOwnerData->m_pOwner);
                } else if (pTile->m_pItemData && pOwnerData && pOwnerData->m_pOwner) {
                    pTile->m_pItemData->m_pOwner = pOwnerData->m_pOwner;
                    pTile->m_pItemData->m_pOwner = pOwnerData->m_pOwner;
                }
            }
            // VC6 matches the original block order when ownership and transfer test bStolen separately.
            if (bStolen) {
                AddToPlayer(pTile);
                UpdateTileSource(pTile);
                g_iContentsStolenValue += pTile->GetItem()->GetValue() * pTile->GetCount();
            } else {
                AddToPlayer(pTile);
            }
            UI_AttachTileToCursor(pTile, 0);
            UI_RequestClearHelpMenu();
        } else {
            MobileActor* pVictim = ContentsActor(pMenu);
            bool bDead = false;
            if (pVictim->IsNotKnockedDownOrOut() &&
                !pVictim->Pickpocket(pTile->GetItem()->GetValue() * pTile->GetCount(),
                                     g_pWorldController->GetMobilePlayer())) {
                if (ContentsObject(pMenu)->m_kObjectType.Get() == OBJECT_TYPE_NPC) {
                    CrimeEvent kCrime;
                    kCrime.m_pCriminal = g_pWorldController->GetMobilePlayer();
                    kCrime.m_fTimestamp = (float)timeGetTime();
                    kCrime.m_iType = CRIME_TYPE_PICKPOCKET;
                    kCrime.m_strBountyKey.assign(g_acEmptyText, strlen(g_acEmptyText));
                    *(NiPoint3*)kCrime.m_afPosition = *g_pWorldController->GetMobilePlayer()->GetReferencePosition();
                    kCrime.m_pVictim = pVictim;
                    if (pVictim->m_cActorType == ACTOR_TYPE_NPC) {
                        NPC* pNPC = ((NPCInstance*)pVictim->GetActorBase())->m_pNPC;
                        kCrime.m_pStolenFrom = pNPC;
                        kCrime.m_pVictimFaction = ((NPCInstance*)pVictim->GetActorBase())->m_pNPC->GetFaction();
                    } else {
                        kCrime.m_pVictimFaction = 0;
                        kCrime.m_pStolenFrom = 0;
                    }
                    kCrime.m_iStolenValue = 25;
                    GetProcessManager(g_pWorldController->m_pMobManager)
                        ->CheckAlarmRadius(kCrime.m_pCriminal, kCrime.m_pWitnesses);
                    if (kCrime.m_pWitnesses->m_uiCount)
                        ((std::list<CrimeEvent>&)g_pWorldController->GetMobilePlayer()->m_kCommittedCrimes)
                            .push_back(kCrime);
                    UI_RequestMenuModeOff(g_idMenuContents);
                }
                g_bUnknown7D3178 = true;
                UI_UpdateEncumbrance();
                if (g_bContentsUpdateRequested && !(unsigned char)iTakeAll) UI_UpdateContentsMenuTiles();
                return 0;
            }
            if (pVictim->IsNotKnockedDownOrOut()) {
                float fProgress = g_pDataHandler->m_pNonDynamicData->GetSkill(SKILL_SNEAK)->m_afProgressActions[1];
                g_pWorldController->GetMobilePlayer()->ExerciseSkill(SKILL_SNEAK, fProgress);
            } else bDead = true;
            if (pTile->m_iCount > 1) {
                pTile = g_pWorldController->m_pInventoryData->SplitTile(&pRest, iAmount);
                bSplit = true;
            }
            NPCInstance* pOwner = (NPCInstance*)ContentsObject(pMenu);
            if (IsActorObject(ContentsObject(pMenu))) {
                ItemData* pData = pTile->m_pItemData;
                BaseObject* pItem = pTile->m_pItem;
                ContentsObject(pMenu)->UnequipItem(pItem, true, pVictim, true, pData);
            }
            FinishPickpocketRemoval(bSplit, pRest, pTile, pMenu, pElement, pcBuffer);
            AnimationData* pAnimation = pReference->GetAttachedAnimationData();
            if (pAnimation) pAnimation->UpdatePose(false);
            pTile->m_iTileType = TILE_TYPE_UNKNOWN_10;
            ((PhysicalObject*)pTile->m_pItem)->AddStolenFlag(pOwner->m_pNPC);
            AddToPlayer(pTile);
            UpdateTileSource(pTile);
            UI_AttachTileToCursor(pTile, 0);
            UI_RequestClearHelpMenu();
            if (bDead && ContentsObject(pMenu)->m_kObjectType.Get() == OBJECT_TYPE_NPC)
                g_iContentsStolenValue += GetTileValue(pTile);
        }
        g_bUnknown7D3178 = true;
        UI_UpdateEncumbrance();
        if (g_bContentsUpdateRequested && !(unsigned char)iTakeAll) UI_UpdateContentsMenuTiles();
        return pRest;
    }
    if (g_bContentsUpdateRequested && !(unsigned char)iTakeAll) UI_UpdateContentsMenuTiles();
    return 0;
}
