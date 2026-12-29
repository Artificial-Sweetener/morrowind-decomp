// Opening the inventory select menu (pick an item from an actor's or a
// container's inventory). The main function's name is MWSE's.
#include <game/actor.h>
#include <game/object.h>
#include <game/reference.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuInventorySelect;                    // 0x007d3c14
extern UI_ID g_idMenuInventorySelect_scrollpane;         // 0x007d3b98
extern UI_ID g_idMenuInventorySelect_prompt;             // 0x007d3bac
extern UI_ID g_idMenuInventorySelect_func;               // 0x007d3c68
extern UI_ID g_idMenuInventorySelect_container_object;   // 0x007d3c3c
extern UI_ID g_idMenuInventorySelect_container;          // 0x007d3c32
extern UI_ID g_idMenuInventorySelect_object_refr;        // 0x007d3c96

Element* __cdecl CreateSkillsMenu(UI_ID id);             // 0x00595400
void UI_BuildInventorySelectMenu(Element* pMenu);        // 0x005d3390: working name
void __cdecl UI_IsConsoleEvent();                        // 0x0058f790
// Fills the menu with the items to choose from; returns how many there are.
int UI_FillInventorySelectMenu();                        // 0x005d3e70: working name

// Opens the menu on pObject's inventory; pfnPicked runs when an item is
// chosen. With nothing to choose the menu closes again and says so.
void __cdecl TES3_UI_showInventorySelectMenu(void* pObject, void (*pfnPicked)(), const char* pcTitle) {   // 0x005d35b0
    Element* pMenu = UI_FindMenu(g_idMenuInventorySelect);
    if (!pMenu) {
        pMenu = CreateSkillsMenu(g_idMenuInventorySelect);
        if (!UI_RestoreSavedLayout(pMenu, g_idMenuInventorySelect, g_idMenuInventorySelect_prompt,
                          g_idMenuInventorySelect_scrollpane, UI_PROPERTY_NULL))
            UI_BuildInventorySelectMenu(pMenu);
        pMenu->SetProperty(UI_PROPERTY_SCROLL_UP, (int)UI_ScrollStepEvent, 0x20);
        pMenu->SetProperty(UI_PROPERTY_SCROLL_DOWN, (int)UI_ScrollStepEvent, 0x20);
        pMenu->SetEventHandler(UI_PROPERTY_UNFOCUS, UI_IsConsoleEvent);
        pMenu->SetEventHandler(UI_PROPERTY_BECOME_FRONT, ReturnTrueHandler);
        pMenu->m_fAlpha = 1.0f;
        pMenu->m_bFlagColourChanged = true;
    }
    pMenu->SetProperty((Property)(unsigned short)g_idMenuInventorySelect_func, (int)pfnPicked, 0x20);
    Element* pPrompt = pMenu->Get58(g_idMenuInventorySelect_prompt);
    if (pPrompt) pPrompt->SetText(pcTitle);
    pMenu->TimingUpdate();
    BaseObject* pContainer = (BaseObject*)pObject;
    Inventory* pInventory = 0;
    if (pContainer->m_kObjectType.Get() == 'AERC' || pContainer->m_kObjectType.Get() == '_CPN'
        || pContainer->m_kObjectType.Get() == 'TNOC') {
        pContainer->GetItemStacks();
        pInventory = &((Actor*)pContainer)->m_kInventory;
    }
    pMenu->SetProperty((Property)(unsigned short)g_idMenuInventorySelect_container_object, (int)pContainer, 8);
    pMenu->SetProperty((Property)(unsigned short)g_idMenuInventorySelect_container, (int)pInventory, 8);
    pMenu->SetText(pContainer->GetName());
    if (!UI_FillInventorySelectMenu()) {
        Element* pOld = UI_FindMenu(g_idMenuInventorySelect);
        if (pOld) {
            Element* pSelect = UI_FindMenu(g_idMenuInventorySelect);
            UI_SaveMenuPosition(pSelect, 0);
            PropertyKey kKey;
            kKey.m_id = g_idMenuInventorySelect_object_refr;
            Reference* pReference = (Reference*)pSelect->GetProperty(kKey, 8, 0, 0).m_pPointer;
            if (pReference && pReference->m_pBaseObject->m_kObjectType.Get() == 'TNOC') {
                ((Actor*)pReference->m_pBaseObject)->OnCloseInventory(pReference, 0);
            }
            delete pOld;
        }
        UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sInventorySelectNoItems), 0, true);
        return;
    }
    pMenu->PerformLayout(1);
    pMenu->TimingUpdate();
    pMenu->PerformLayout(1);
}
