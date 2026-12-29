// Creating an enchanted item, either through a service or by the player's own skill.
#include <stdlib.h>
#include <string.h>
#include <game/audio_controller.h>
#include <game/armor.h>
#include <game/book.h>
#include <game/clothing.h>
#include <game/data_handler.h>
#include <game/inventory_data.h>
#include <game/item_data.h>
#include <game/magic.h>
#include <game/magic_effect.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/skill.h>
#include <game/ui.h>
#include <game/weapon.h>
#include <game/world_controller.h>

extern bool g_bEnchantingService;
extern int g_iUnknown7D3620;
extern int g_iUnknown7D35CC;
extern int g_iUnknown7D3664;
extern int g_iUnknown7D35F4;
extern Enchantment* g_pUnknown7D363C;
extern int g_aiEffectRangeNameSettings[];
extern UI_ID g_idMenuEnchantment_scroll;
extern UI_ID g_idMenuEnchantment_currentcharge;
extern UI_ID g_idMenuEnchantment_Cost;
extern UI_ID g_idMenuEnchantment_EnchantmentCharge;
extern UI_ID g_idMenuEnchantment_soulcharge;
extern UI_ID g_idMenuEnchantment_casttype;
extern UI_ID g_idMenuEnchantment_SoulGem;
extern UI_ID g_idMenuEnchantment_Item;
extern UI_ID g_idMenuEnchantment_SpellName;
extern UI_ID g_idMenuEnchantment_EnchantmentCost;
extern UI_ID g_idMenuEnchantment_chance;
extern UI_ID g_idMenuEnchantment_Area;
extern UI_ID g_idMenuEnchantment_Skill;
extern UI_ID g_idMenuEnchantment_Attribute;
extern UI_ID g_idMenuEnchantment_Duration;
extern UI_ID g_idMenuEnchantment_MagLow;
extern UI_ID g_idMenuEnchantment_MagHigh;

bool UI_EnchantingServiceTookItem();   // 0x005c6ca0: working name
void UI_EnchantingFailed(BaseObject* pObject, ItemData* pData);   // 0x005c6390: working name
std::string UI_GetTextWithoutCursor(Element* pInput);   // 0x0064aac0
bool UI_RollEnchantSuccess(float fChance);
void UI_FillEnchantmentMenu(Element* pMenu);
void UI_EnchantmentMenuUpdate();
bool UI_IsNotEnchantmentOrIsInventory(Element*, int, int, int, Element*);
bool UI_DialogKeyHandler(Element*, int, int, int, Element*);
void LoadMenuPosition(Element* pMenu, int iArg);

static inline Element* GetElementProperty(Element* pMenu, PropertyKey kKey) {
    return (Element*)pMenu->GetProperty(*(int*)&kKey, 8, 0, 0).m_pPointer;
}

static inline int GetRowInt(Element* pRow, int iKey) {
    return pRow->GetProperty(iKey, 1, 0, 0).m_iInteger;
}

static inline int GetIntProperty(Element* pElement, PropertyKey kKey) {
    return pElement->GetProperty(kKey, 1, 0, 0).m_iInteger;
}


static inline int GetEffectValue(Element* pElement) {
    PropertyKey kValue;
    kValue.m_id = g_idMenuEnchantment_Effect;
    return pElement->GetProperty(*(int*)&kValue, 1, 0, 0).m_iInteger;
}

static inline BaseObject* GetItem(Element* pSlot) {
    PropertyKey kGem;
    kGem.m_id = g_idMenuEnchantment_SoulGem;
    return (BaseObject*)GetElementProperty(pSlot, kGem);
}

static inline ItemData* GetData(Element* pSlot) {
    return (ItemData*)GetElementProperty(pSlot, *(PropertyKey*)&g_idMenuEnchantment_Item);
}

// The two magnitude limits are copied together.
struct Magnitudes {
    int iMin;
    int iMax;
};

static inline void CopyEffect(Effect& kTo, const Effect& kFrom) {
    kTo.m_sEffectID = kFrom.m_sEffectID;
    kTo.m_cSkillID = kFrom.m_cSkillID;
    kTo.m_cAttributeID = kFrom.m_cAttributeID;
    kTo.m_cRangeType = kFrom.m_cRangeType;
    kTo.m_iRadius = kFrom.m_iRadius;
    kTo.m_iDuration = kFrom.m_iDuration;
    *(Magnitudes*)&kTo.m_iMagnitudeMin = *(const Magnitudes*)&kFrom.m_iMagnitudeMin;
}

static inline void ShowMessage(int iSetting) {
    UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(iSetting), 0, true);
}

static inline void CloseEnchantmentMenu() {
    Element* pOpen = UI_FindMenu(g_idMenuEnchantment);
    if (pOpen) delete pOpen;
    MenuInputController* pInput = g_pWorldController->m_pMenuController->m_pMenuInputController;
    pInput->m_pTextInputFocus = 0;
    Element* pDialog = UI_FindMenu(g_idMenuDialog);
    if (pDialog && g_bEnchantingService) UI_DialogKeyHandler(pDialog, 0, 0, 0, pDialog);
    else UI_RequestMenuModeOff(0);
}

static inline void RefreshInventory() {
    g_pWorldController->m_pInventoryData->ClearIcons(2);
    g_pWorldController->m_pInventoryData->AddInventoryItems(&g_pWorldController->GetMobilePlayer()->GetNPCInstance()->m_kInventory, 2);
    UI_UpdateInventoryTiles();
    UI_UpdateInventoryWindowTitle();
}

static inline void ReopenEnchantmentMenu() {
    Element* pOpen = UI_FindMenu(g_idMenuEnchantment);
    if (!pOpen) {
        pOpen = UI_CreateMenu(g_idMenuEnchantment);
        g_iUnknown7D3620 = 0;
        g_iUnknown7D35CC = 0;
        g_iUnknown7D3664 = 0;
        g_iUnknown7D35F4 = 0;
        g_pUnknown7D363C = new Enchantment;
        UI_FillEnchantmentMenu(pOpen);
        pOpen->SetProperty(UI_PROPERTY_SCROLL_UP, (int)UI_ScrollStepEvent, 0x20);
        pOpen->SetProperty(UI_PROPERTY_SCROLL_DOWN, (int)UI_ScrollStepEvent, 0x20);
        pOpen->SetProperty(UI_PROPERTY_UPDATE, (int)UI_EnchantmentMenuUpdate, 0x20);
        pOpen->SetProperty(UI_PROPERTY_UNFOCUS, (int)UI_IsNotEnchantmentOrIsInventory, 0x20);
        pOpen->SetProperty(UI_PROPERTY_BECOME_FRONT, (int)UI_EnchantmentFocusSpellName, 0x20);
    }
    LoadMenuPosition(pOpen, 0);
    g_pWorldController->m_pMenuController->m_pMenuInputController->FlushBufferedTextEvents();
    UI_ShowInventoryFor(0, UI_PROPERTY_VISIBILITY_HIDE, 0, 0, 0);
    pOpen->TimingUpdate();
    pOpen->PerformLayout(1);
}

static inline Element* GetList(Element* pMenu) {
    PropertyKey kScroll;
    kScroll.m_id = g_idMenuEnchantment_scroll;
    return WidgetScrollPane_GetContentPane(GetElementProperty(pMenu, kScroll));
}

static inline int EffectId(MagicEffect* pEffect) {
    return pEffect->m_iID;
}

bool TES3_AttemptCreateEnchantedItem() {   // 0x005c3d90
    if (g_bEnchantingService && UI_EnchantingServiceTookItem()) return true;
    Element* pMenu = UI_FindMenu(g_idMenuEnchantment);
    if (!pMenu) return true;
    Element* pList = GetList(pMenu);
    if (!pList) return true;
    Element* pCurrent = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuEnchantment_currentcharge);
    Element* pPrice = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuEnchantment_Cost);
    PropertyKey kCharge;
    kCharge.m_id = g_idMenuEnchantment_EnchantmentCharge;
    Element* pCharge = GetElementProperty(pMenu, kCharge);
    Element* pSoulCharge = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuEnchantment_soulcharge);
    Element* pType = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuEnchantment_casttype);
    Element* pGemSlot = pMenu->Get58(g_idMenuEnchantment_SoulGem);
    int iCastType = GetIntProperty(pType, *(PropertyKey*)&g_idMenuEnchantment_casttype);
    if (!GetItem(pGemSlot)) {
        ShowMessage(0x231);
        return true;
    }

    // The total enchantment must fit the item. The cast cost must fit the soul's charge.
    if (GetEffectValue(pCurrent) > GetEffectValue(pCharge)) {
        ShowMessage(0x21A);
        return true;
    }
    int iCount;
    int iIndex;
    if ((iCount = pList->m_vChildren.size()) < 1) {
        ShowMessage(0x298);
        return true;
    }
    Element* pName = GetElementProperty(pMenu, *(PropertyKey*)&g_idMenuEnchantment_SpellName);
    if (!_stricmp(pName->GetText(), "|")) {
        ShowMessage(0x206);
        return true;
    }
    PropertyKey kGem;
    kGem.m_id = g_idMenuEnchantment_SoulGem;
    if (!GetElementProperty(pMenu->Get58(g_idMenuEnchantment_Item), kGem)) {
        ShowMessage(0x207);
        return true;
    }

    Element* pCost = pMenu->Get58(g_idMenuEnchantment_EnchantmentCost);
    int iCost = GetEffectValue(pCost);
    if (!iCost) {
        ShowMessage(0x295);
        return true;
    }
    if (iCost > GetEffectValue(pSoulCharge)) {
        ShowMessage(0x297);
        return true;
    }
    unsigned int uiPrice = GetEffectValue(pPrice);
    if (!g_bEnchantingService || (unsigned int)g_pWorldController->GetMobilePlayer()->GetGoldHeld() >= uiPrice) {
        if (g_bEnchantingService) {
            g_pWorldController->GetMobilePlayer()->ModGoldHeld(-(int)uiPrice);
            int iGold = GetBarterActor()->m_iBarterGold;
            MobileActor* pMerchant = GetBarterActor();
            iGold += uiPrice;
            pMerchant->m_iBarterGold = iGold;
        }

        Element* pInput = pMenu->Get58(g_idMenuEnchantment_SpellName);
        char* pcName = (char*)malloc(UI_GetTextWithoutCursor(pInput).size() + 1);
        strcpy(pcName, UI_GetTextWithoutCursor(pInput).c_str());
        Element* pCast = pMenu->Get58(g_idMenuEnchantment_casttype);
        g_pUnknown7D363C->m_ucCastType = GetIntProperty(pCast, *(PropertyKey*)&g_idMenuEnchantment_casttype);

        Element* pItemSlot = pMenu->Get58(g_idMenuEnchantment_Item);
        BaseObject* pObject = GetItem(pItemSlot);
        ItemData* pData = GetData(pItemSlot);
        for (int i = 0; i < iCount; i++) {
            Element* pRow = pList->m_vChildren[i];
            PropertyKey kChance;
            kChance.m_id = g_idMenuEnchantment_chance;
            float fChance = GetRowInt(pRow, *(int*)&kChance);
            if (!UI_RollEnchantSuccess(fChance)) goto failed;
            PropertyKey kEffect;
            kEffect.m_id = g_idMenuEnchantment_Effect;
            MagicEffect* pEffect = (MagicEffect*)GetElementProperty(pRow, kEffect);
            int iEffect = pEffect->m_iID;
            Effect kNew;
            int iArea = GetRowInt(pRow, *(int*)&g_idMenuEnchantment_Area);
            kNew.m_sEffectID = iEffect;
            kNew.m_iRadius = iArea;
            if (g_auiEffectFlags[EffectId(pEffect)] & EFFECT_FLAG_TARGET_SKILL) {
                PropertyKey kSkill;
                kSkill.m_id = g_idMenuEnchantment_Skill;
                kNew.m_cSkillID = GetIntProperty(pRow, kSkill);
            }
            if (g_auiEffectFlags[EffectId(pEffect)] & EFFECT_FLAG_TARGET_ATTRIBUTE) {
                kNew.m_cAttributeID = GetRowInt(pRow, *(int*)&g_idMenuEnchantment_Attribute);
            }
            if (iCastType == ENCHANTMENT_CAST_CONSTANT) kNew.m_iDuration = 0;
            else kNew.m_iDuration = GetRowInt(pRow, *(int*)&g_idMenuEnchantment_Duration);
            kNew.m_iMagnitudeMin = GetRowInt(pRow, *(int*)&g_idMenuEnchantment_MagLow);
            PropertyKey kHigh;
            kHigh.m_id = g_idMenuEnchantment_MagHigh;
            kNew.m_iMagnitudeMax = GetIntProperty(pRow, kHigh);
            if (iCastType == ENCHANTMENT_CAST_CONSTANT) kNew.m_cRangeType = 0;
            else if (!_stricmp(pRow->GetText(), (const char*)g_pWorldController->GetGameSettingValue(g_aiEffectRangeNameSettings[0]))) kNew.m_cRangeType = 0;
            else {
                signed char cRange;
                if (!_stricmp(pRow->GetText(), (const char*)g_pWorldController->GetGameSettingValue(g_aiEffectRangeNameSettings[1]))) cRange = 1;
                else cRange = 2;
                kNew.m_cRangeType = cRange;
            }
            CopyEffect(g_pUnknown7D363C->m_akEffects[i], kNew);
        }

        {
            g_pUnknown7D363C->m_usMaxCharge = GetEffectValue(pSoulCharge);
            g_pUnknown7D363C->m_usChargeCost = GetEffectValue(pCurrent);
            g_pUnknown7D363C->m_ucCastType = GetIntProperty(pType, *(PropertyKey*)&g_idMenuEnchantment_casttype);
            NonDynamicData* pDataHandler = g_pDataHandler->m_pNonDynamicData;
            pDataHandler->AddNewObject(g_pUnknown7D363C);

            Inventory* pInventory = &g_pWorldController->GetMobilePlayer()->m_pNPCInstance->m_kInventory;
            pInventory->RemoveItemCount(g_pWorldController->GetMobilePlayer(), pObject, pData, 1, false);
            if (pData) delete pData;
            AudioController* pAudio = g_pWorldController->m_pAudioController;
            g_pDataHandler->AddSoundById("enchant success", 0, 0, pAudio->m_ucVolumeMaster * pAudio->m_ucVolumeEffects / 250, 1.0f, 0);
            if (pObject->m_kObjectType.Get() == OBJECT_TYPE_ARMOR) {
                Armor* pNew = new Armor;
                pNew->Copy(pObject, 1);
                pNew->SetName(pcName);
                pNew->SetID(g_szEmptyString);
                pNew->SetEnchantment(g_pUnknown7D363C);
                g_pDataHandler->m_pNonDynamicData->AddNewObject(pNew);
                pInventory->AddItemCount(g_pWorldController->GetMobilePlayer(), pNew, 1, 0);
            }
            if (pObject->m_kObjectType.Get() == OBJECT_TYPE_WEAPON) {
                Weapon* pNew = new Weapon;
                pNew->Copy(pObject, 1);
                pNew->SetName(pcName);
                pNew->SetID(g_szEmptyString);
                pNew->SetEnchantment(g_pUnknown7D363C);
                g_pDataHandler->m_pNonDynamicData->AddNewObject(pNew);
                pInventory->AddItemCount(g_pWorldController->GetMobilePlayer(), pNew, 1, 0);
            }
            if (pObject->m_kObjectType.Get() == OBJECT_TYPE_CLOTHING) {
                Clothing* pNew = new Clothing;
                pNew->Copy(pObject, 1);
                pNew->SetName(pcName);
                pNew->SetID(g_szEmptyString);
                pNew->SetEnchantment(g_pUnknown7D363C);
                g_pDataHandler->m_pNonDynamicData->AddNewObject(pNew);
                pInventory->AddItemCount(g_pWorldController->GetMobilePlayer(), pNew, 1, 0);
            }
            if (pObject->m_kObjectType.Get() == OBJECT_TYPE_BOOK) {
                Book* pNew = new Book;
                pNew->Copy(pObject, 1);
                pNew->SetName(pcName);
                pNew->SetID(g_szEmptyString);
                pNew->SetEnchantment(g_pUnknown7D363C);
                pNew->SetSourceMod(0);
                pNew->SetFlag01(false);
                pNew->m_uiTextFileOffset = 0;
                g_pDataHandler->m_pNonDynamicData->AddNewObject(pNew);
                pInventory->AddItemCount(g_pWorldController->GetMobilePlayer(), pNew, 1, 0);
            }

            pGemSlot = pMenu->Get58(g_idMenuEnchantment_SoulGem);
            BaseObject* pGem = GetItem(pGemSlot);
            ItemData* pGemData = (ItemData*)GetElementProperty(pGemSlot, *(PropertyKey*)&g_idMenuEnchantment_Item);
            if (pGemData->m_pScript) {
                if (((Script*)pGemData->m_pScript)->GetLocalVarIndexAndType("OnPCSoulGemUse", &iIndex) == 's') {
                    pGemData->m_pVariables->m_psShortValues[iIndex] = 1;
                }
            }
            if (pGem && _stricmp(pGem->GetObjectID(), "Misc_SoulGem_Azura")) {
                pInventory->RemoveItemCount(g_pWorldController->GetMobilePlayer(), pGem, pGemData, 1, false);
                if (pGemData) delete pGemData;
                ShowMessage(0x299);
            } else {
                pGemData->m_fCharge = -1.0f;
                g_pWorldController->GetMobilePlayer()->GetNPCInstance()->m_kInventory.DeleteItemData(pGem, pGemData);
            }
            if (!g_bEnchantingService) {
                float fProgress = g_pDataHandler->m_pNonDynamicData->GetSkill(SKILL_ENCHANT)->GetProgressAction(2);
                g_pWorldController->GetMobilePlayer()->ExerciseSkill(SKILL_ENCHANT, fProgress);
            }
            CloseEnchantmentMenu();
            RefreshInventory();
            UI_UpdateContainerContents(1);
            if (g_bEnchantingService) {
                Element* pDialog = UI_FindMenu(g_idMenuDialog);
                pDialog->ShowWithEvent(true);
            }
            if (pcName) delete pcName;
            return true;
        }

failed:
        UI_EnchantingFailed(pObject, pData);
        RefreshInventory();
        CloseEnchantmentMenu();
        return true;
    } else {
        ShowMessage(0x208);
        CloseEnchantmentMenu();
        ReopenEnchantmentMenu();
        return true;
    }
}
