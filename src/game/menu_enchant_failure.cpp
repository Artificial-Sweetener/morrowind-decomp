// A failed attempt at enchanting: the soul is lost, and Azura's Star survives.
#include <string.h>
#include <game/audio_controller.h>
#include <game/data_handler.h>
#include <game/item_data.h>
#include <game/magic.h>
#include <game/mobile.h>
#include <game/actor.h>
#include <game/script.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern Enchantment* g_pUnknown7D363C;    // 0x007d363c
extern UI_ID g_idMenuEnchantment_SoulGem;
extern UI_ID g_idMenuEnchantment_Item;

static inline Element* GetElementProperty(Element* pElement, PropertyKey kKey) {
    return (Element*)pElement->GetProperty(*(int*)&kKey, 8, 0, 0).m_pPointer;
}

static inline BaseObject* GetItem(Element* pSlot) {
    PropertyKey kGem;
    kGem.m_id = g_idMenuEnchantment_SoulGem;
    return (BaseObject*)GetElementProperty(pSlot, kGem);
}

static inline ItemData* GetData(Element* pSlot) {
    return (ItemData*)GetElementProperty(pSlot, *(PropertyKey*)&g_idMenuEnchantment_Item);
}

void UI_EnchantingFailed(BaseObject* pObject, ItemData* pData) {   // 0x005c6390
    int iIndex;
    Element* pMenu = UI_FindMenu((unsigned short)g_idMenuEnchantment);
    UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(0x21F), 0, true);
    AudioController* pAudio = g_pWorldController->m_pAudioController;
    g_pDataHandler->AddSoundById("enchant fail", 0, 0, pAudio->m_ucVolumeMaster * pAudio->m_ucVolumeEffects / 250, 1.0f, 0);

    Element* pSlot = pMenu->FindChild((unsigned short)g_idMenuEnchantment_SoulGem);
    BaseObject* pGem = GetItem(pSlot);
    ItemData* pGemData = GetData(pSlot);

    if (pGemData->m_pScript) {
        if (((Script*)pGemData->m_pScript)->GetLocalVarIndexAndType("OnPCSoulGemUse", &iIndex) == 's')
            pGemData->m_pVariables->m_psShortValues[iIndex] = 1;
    }
    if (pGem && _stricmp(pGem->GetObjectID(), "Misc_SoulGem_Azura")) {
        Actor* pNPC = g_pWorldController->GetMobilePlayer()->m_pNPCInstance;
        pNPC->m_kInventory.RemoveItemData(g_pWorldController->GetMobilePlayer(), pGem, pGemData);
    } else {
        pGemData->m_fCharge = -1.0f;
        g_pWorldController->GetMobilePlayer()->GetNPCInstance()->m_kInventory.DeleteItemData(pGem, pGemData);
    }
    delete g_pUnknown7D363C;
}
