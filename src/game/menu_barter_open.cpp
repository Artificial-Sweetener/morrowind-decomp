// Opening the barter menu on a merchant. Function names are working names.
#include <game/actor.h>
#include <game/inventory_data.h>
#include <game/object.h>
#include <game/ui.h>
#include <game/world_controller.h>
#include <game/object_type.h>

extern UI_ID g_idMenuBarter_ObjectContainer;        // 0x007d2710
extern UI_ID g_idMenuBarter_Actor;                  // 0x007d27ec
extern int g_iUnknown7D2878;                        // 0x007d2878
extern int g_iBarterPrice;                          // 0x007d287c
extern void* g_pUnknown7D2894;                      // 0x007d2894

Element* __cdecl CreateSkillsMenu(UI_ID id);        // 0x00595400: creates a menu; working name
void UI_SetupBarterMenu(Element* pMenu);            // 0x005a2de0
void __cdecl LoadMenuPosition(Element* pMenu, int iArg);   // 0x005972c0
void UI_UpdateBarterTotals();                       // 0x005a5620: working name

class UI_CloneHolder {
public:
    void Restock();                                 // 0x004957e0: working name
};

static inline void SetPointer(Element* pMenu, UI_ID id, void* pValue) {
    PropertyValue kValue;
    kValue.m_pPointer = pValue;
    pMenu->SetProperty((Property)(unsigned short)id, kValue, 8);
}

void UI_OpenBarterMenu(Actor* pMerchant) {   // 0x005a3c00
    Element* pMenu = UI_FindMenu(g_idMenuBarter);
    if (!pMenu) {
        pMenu = CreateSkillsMenu(g_idMenuBarter);
        UI_SetupBarterMenu(pMenu);
    }
    UI_RequestMenuModeOn(g_idMenuBarter);
    LoadMenuPosition(pMenu, 0);
    g_iUnknown7D2878 = 0;
    g_iBarterPrice = 0;
    g_pUnknown7D2894 = 0;
    pMenu->PerformLayout(1);
    pMenu->TimingUpdate();
    pMenu->SetProperty((Property)(unsigned short)g_idMenuBarter_ObjectContainer, (int)pMerchant, 8);
    if (pMerchant->m_kObjectType.Get() == OBJECT_TYPE_CREATURE) {
        ((UI_CloneHolder*)pMerchant)->Restock();
        SetPointer(pMenu, g_idMenuBarter_Container, pMerchant->GetInventory());
    } else if (pMerchant->m_kObjectType.Get() == OBJECT_TYPE_NPC) {
        ((UI_CloneHolder*)pMerchant)->Restock();
        SetPointer(pMenu, g_idMenuBarter_Container, pMerchant->GetInventory());
    } else if (pMerchant->m_kObjectType.Get() == OBJECT_TYPE_CONTAINER) {
        ((UI_CloneHolder*)pMerchant)->Restock();
        SetPointer(pMenu, g_idMenuBarter_Container, pMerchant->GetInventory());
    }
    pMenu->SetText(pMerchant->GetName());
    pMenu->SetProperty((Property)(unsigned short)g_idMenuBarter_Actor, (int)pMerchant, 8);
    pMenu->SetProperty(UI_PROPERTY_BECOME_FRONT, (int)&ReturnTrueHandler, 0x20);
    g_pWorldController->m_pInventoryData->ClearIcons(8);
    PropertyKey kActor;
    kActor = *(PropertyKey*)&g_idMenuBarter_Actor;
    Actor* pActor = (Actor*)pMenu->GetProperty(kActor, 8, 0, 0).m_pPointer;
    g_pWorldController->m_pInventoryData->AddEquippedTiles(pActor, 8);
    PropertyKey kActorAgain = *(PropertyKey*)&g_idMenuBarter_Actor;
    Actor* pActorAgain = (Actor*)pMenu->GetProperty(kActorAgain, 8, 0, 0).m_pPointer;
    g_pWorldController->m_pInventoryData->RemoveEquippedTiles(pActorAgain, 8);
    UI_UpdateBarterTotals();
    UI_ScrollPane_UpdateScrollBars(pMenu);
    pMenu->PerformLayout(1);
    UI_RefreshInventoryMenu();
    UI_UpdateEncumbrance();
}
