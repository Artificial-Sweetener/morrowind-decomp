// Open the quantity menu for a stack in the inventory or barter window.
#include <stdio.h>
#include <string.h>
#include <game/inventory_data.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuQuantity;
extern UI_ID g_idMenuQuantity_brick;
extern UI_ID g_idMenuQuantity_amount;
extern UI_ID g_idMenuQuantity_equip;
extern UI_ID g_idMenuQuantity_iamount;
extern UI_ID g_idMenuQuantity_scrollbar;
extern UI_ID g_idMenuQuantity_object;
extern UI_ID g_idMenuQuantity_type;
extern UI_ID g_idMenuQuantity_message;
extern UI_ID g_idMenuQuantity_title;
extern UI_ID g_idPartScrollBar_max;
extern UI_ID g_idPartScrollBar_jump_x;
extern UI_ID g_idPartScrollBar_current;

Element* __cdecl CreateSkillsMenu(UI_ID id);        // 0x00595400
void __cdecl UI_BuildQuantityMenu(Element* pMenu);  // 0x00602d70
void __cdecl UI_IsConsoleEvent();                   // 0x0058f790
bool UI_QuantityMenuOk();                           // 0x006037c0
void __cdecl UI_RequestClearHelpMenu();             // 0x00595e20

// The setting table spells both names "Quanity".
enum { GMST_sQuanityMenuMessage01 = 0x341, GMST_sQuanityMenuMessage02 = 0x342 };

static inline void DisplayAmount(Element* pMenu, Element* pAmount, char* pcBuffer, int iCount) {
    pMenu->SetProperty(g_idMenuQuantity_iamount, iCount, 1);
    sprintf(pcBuffer, "%i", iCount);
    pAmount->SetText(pcBuffer);
}

void __cdecl UI_ShowCountMenu(const char* pcName, float fCount, InventoryTile* pTile, Element* pElement,
                              int iUseStackLimit, int iEquip) {   // 0x00603170
    char acName[64];
    strcpy(acName, pcName);
    Element* pMenu = UI_FindMenu(g_idMenuQuantity);
    if (strcmp(acName, "Gold_001") == 0)
        strcpy(acName, (const char*)g_pWorldController->GetGameSettingValue(GMST_sGold));
    UI_RequestClearHelpMenu();
    if (!pMenu) {
        pMenu = CreateSkillsMenu(g_idMenuQuantity);
        UI_BuildQuantityMenu(pMenu);
        pMenu->SetProperty(UI_PROPERTY_UNFOCUS, (int)UI_IsConsoleEvent, 0x20);
        pMenu->SetEventHandler(UI_PROPERTY_ENTER, (void*)UI_QuantityMenuOk);
    }
    pMenu->SetProperty(g_idMenuQuantity_equip, iEquip, 1);
    Element* pMessage = pMenu->Get58(g_idMenuQuantity_message);
    Element* pAmount = pMenu->Get58(g_idMenuQuantity_amount);
    Element* pScrollbar = pMenu->Get58(g_idMenuQuantity_scrollbar);
    Element* pTitle = pMenu->Get58(g_idMenuQuantity_title);
    if (pTile->GetTileType() == TILE_TYPE_INVENTORY && UI_FindMenu(g_idMenuBarter))
        pTitle->SetText((const char*)g_pWorldController->GetGameSettingValue(GMST_sQuanityMenuMessage01));
    else if (pTile->GetTileType() == TILE_TYPE_BARTER)
        pTitle->SetText((const char*)g_pWorldController->GetGameSettingValue(GMST_sQuanityMenuMessage02));

    if (pMessage && pAmount && pScrollbar) {
        char* pcBuffer = g_kThreadSafeStringBuffer.Get();
        if (strcmp(acName, "Gold_001") == 0)
            strcpy(acName, (const char*)g_pWorldController->GetGameSettingValue(GMST_sGold));
        pMenu->TimingUpdate();
        if (!(unsigned char)iUseStackLimit) {
            PropertyValue kType;
            kType.m_iInteger = 1;
            pMenu->SetProperty(g_idMenuQuantity_type, kType, 1);
        }
        pMenu->SetProperty(g_idMenuQuantity_brick, (int)pElement, 8);
        PropertyValue kValue;
        // This placement gives VC6 the original register allocation and a single shared write.
        if ((unsigned char)iUseStackLimit) {
            int iCount = (int)fCount;
            int iMax = iCount - 1;
            pScrollbar->SetProperty(g_idPartScrollBar_max, iMax, 1);
            pScrollbar->SetProperty(g_idPartScrollBar_current, iMax, 1);
            DisplayAmount(pMenu, pAmount, pcBuffer, iCount);
        } else {
            kValue.m_iInteger = 100;
            pScrollbar->SetProperty(g_idPartScrollBar_max, kValue, 1);
            kValue.m_iInteger = 50;
            pScrollbar->SetProperty(g_idPartScrollBar_current, kValue, 1);
            int iCount = (int)fCount;
            DisplayAmount(pMenu, pAmount, pcBuffer, iCount);
        }
        if (fCount > 10.0f) {
            kValue.m_iInteger = (int)(fCount / (fCount * 0.5f));
            pScrollbar->SetProperty(g_idPartScrollBar_jump_x, kValue, 1);
        }
        if (!acName[0]) pMessage->SetText((const char*)g_pWorldController->GetGameSettingValue(GMST_sNoName));
        else pMessage->SetText(acName);
    }
    // Both object writes occur even when a control is missing.
    pMenu->SetProperty(g_idMenuQuantity_object, (int)pTile, 8);
    pMenu->SetProperty(g_idMenuQuantity_object, (int)pTile, 8);
    pMenu->PerformLayout(true);
    pMenu->TimingUpdate();
    pMenu->PerformLayout(true);
}
