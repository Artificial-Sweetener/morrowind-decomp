// The quick key menu's "what to assign" answer. Function names are working names.
#include <stdio.h>
#include <game/string_buffer.h>
#include <game/ui.h>

extern void (*g_pfnSelectFilter)();                 // 0x007d3ca0

struct SelectPlayer {
    char m_pad000[0x560];
    void* m_pInventory;                             // +0x560
};
struct SelectGame {
    SelectPlayer* GetPlayer();                      // 0x0040ff20
    const char* GetSettingText(int iID);            // 0x0040f930
};
extern SelectGame* g_pSelectGame;                   // 0x007c67dc

bool UI_InventoryFilterUsable();                    // 0x00608a90
bool UI_QuickMenuAssignSelected();                  // 0x00608af0
void __cdecl TES3_UI_showInventorySelectMenu(void* pInventory, void (*pfnPicked)(), const char* pcTitle);   // 0x005d35b0
int UI_GetMessageBoxButton();                       // 0x005f2160
void UI_ShowMagicSelectMenu();                      // 0x005e7580
void UI_LeaveMenuMode();                            // 0x00595450: working name; tells every open menu

bool UI_QuickKeyChoice(Element* pMenu, int iEvent, int iData0, int iData1, Element* pSource) {   // 0x00607540
    pMenu = UI_FindMenu(g_idMenuQuick);
    if (!pMenu) {
        UI_LeaveMenuMode();
        return false;
    }
    pMenu->TimingUpdate();
    if (UI_GetMessageBoxButton() == 0) {
        g_pfnSelectFilter = (void (*)())UI_InventoryFilterUsable;
        void* pInventory = g_pSelectGame->GetPlayer()->m_pInventory;
        TES3_UI_showInventorySelectMenu(pInventory, (void (*)())UI_QuickMenuAssignSelected,
                                        g_pSelectGame->GetSettingText(0x35D));
    } else if (UI_GetMessageBoxButton() == 1) {
        UI_ShowMagicSelectMenu();
    } else if (UI_GetMessageBoxButton() == 2) {
        PropertyKey kKey;
        kKey.m_id = g_idMenuQuick_selectedquickkey;
        Element* pSlot = (Element*)pMenu->GetProperty(kKey, 8, 0, 0).m_pPointer;
        if (pSlot) {
            PropertyKey kObject = *(PropertyKey*)&g_idMenuQuick_quickobject;
            int iKey = pSlot->GetProperty(kObject, 1, 0, 0).m_iInteger;
            g_akQuickKeys[iKey].m_pItemData = 0;
            g_akQuickKeys[iKey].m_pObject = 0;
            g_akQuickKeys[iKey].m_pSpell = 0;
            g_akQuickKeys[iKey].m_iType = 0;
            pSlot->DestroyChildren();
            char* pcText = g_kThreadSafeStringBuffer.Get();
            sprintf(pcText, "%d", iKey);
            Element* pLabel = pSlot->CreateLabel(UI_PROPERTY_NULL, pcText, 0, 0);
            PropertyValue kBorder;
            kBorder.m_iInteger = 4;
            pLabel->SetProperty(UI_PROPERTY_BORDER, kBorder, 1);
            pLabel->m_iBorderLeft = 0x14;
            pLabel->m_bFlagConsumeMouseEvents = false;
        }
    }
    pMenu->PerformLayout(1);
    return true;
}
