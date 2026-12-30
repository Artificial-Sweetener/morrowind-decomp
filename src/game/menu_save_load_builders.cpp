// Building the load and save menus. Function names are working names.
#include <stdio.h>
#include <game/game.h>
#include <game/ui.h>
#include <game/ui_parts.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuLoad;                          // 0x007d4080
extern UI_ID g_idMenuLoad_savelabel;                // 0x007d4098
extern UI_ID g_idMenuLoad_SaveScroll;               // 0x007d4070
extern UI_ID g_idMenuLoad_Okbutton;                 // 0x007d4068
extern UI_ID g_idMenuSave;                          // 0x007d5c20
extern UI_ID g_idMenuSave_savelabel;                // 0x007d5bc8
extern UI_ID g_idMenuSave_SaveScroll;               // 0x007d5c0c
extern UI_ID g_idMenuSave_Cancelbutton;             // 0x007d5da8
extern UI_ID g_idMenuMulti_uses_small_help;         // 0x007d4ae8
extern char g_acUnknown7D5C44[];                    // 0x007d5c44: the save menu's title text

void __cdecl UI_IsConsoleEvent();                   // 0x0058f790
void UI_FreeLoadMenuFiles(Element*);            // 0x005dd170
bool __cdecl UI_CancelLoadMenu();   // 0x005dd6b0
bool UI_SaveEventFilter(Element*, int, int, int, Element*);// 0x006116b0
void UI_FreeSaveMenuFiles(Element*);            // 0x006116f0
bool UI_SaveOverClick(int, int, int, int, Element*);// 0x00611770
bool __cdecl UI_CancelSaveMenu();   // 0x00611c70

void UI_BuildLoadMenu(Element* pMenu) {   // 0x005dce20
    pMenu->TimingUpdate();
    pMenu->CreateWidget(g_idMenuLoad, UI_CreatePartNonDragMenu, true);
    pMenu->SetAutoWidth(false);
    pMenu->SetAutoHeight(false);
    PropertyValue kHeight;
    kHeight.m_iInteger = 0x186;
    pMenu->SetProperty(UI_PROPERTY_HEIGHT, kHeight, 1);
    PropertyValue kWidth;
    kWidth.m_iInteger = 0x138;
    pMenu->SetProperty(UI_PROPERTY_WIDTH, kWidth, 1);
    pMenu->SetProperty(UI_PROPERTY_UNFOCUS, (int)UI_IsConsoleEvent, 0x20);
    pMenu->SetProperty(UI_PROPERTY_DESTROY, (int)UI_FreeLoadMenuFiles, 8);
    PropertyValue kHelp;
    kHelp.m_iInteger = UI_PROPERTY_TRUE;
    pMenu->SetProperty((Property)(unsigned short)g_idMenuMulti_uses_small_help, kHelp, 0x10);
    Element* pList = pMenu->CreateBlock((UI_ID)UI_PROPERTY_NULL, 0);
    pList->m_fWidthProportional = 1.0f;
    pList->m_fHeightProportional = 1.0f;
    PropertyValue kFlow;
    kFlow.m_iInteger = UI_PROPERTY_TOP_TO_BOTTOM;
    pList->SetProperty(UI_PROPERTY_FLOW, kFlow, 0x10);
    pList->CreateLabel(g_idMenuLoad_savelabel, (const char*)g_pWorldController->GetGameSettingValue(GMST_sLoadGame), 0, 0);
    pList->CreateWidget(g_idMenuLoad_SaveScroll, UI_CreatePartHorizontalScrollPane, false);
    Element* pFooter = pMenu->CreateBlock((UI_ID)UI_PROPERTY_NULL, 0);
    pFooter->m_fWidthProportional = 1.0f;
    pFooter->SetAutoHeight(true);
    PropertyValue kButtonFlow;
    kButtonFlow.m_iInteger = UI_PROPERTY_TOP_TO_BOTTOM;
    pFooter->SetProperty(UI_PROPERTY_FLOW, kButtonFlow, 0x10);
    PropertyValue kAlign;
    kAlign.m_fFloat = 1.0f;
    pFooter->SetProperty(UI_PROPERTY_ALIGN_X, kAlign, 2);
    Element* pOk = pFooter->CreateWidget(g_idMenuLoad_Okbutton, UI_CreatePartButton, false);
    pOk->SetProperty(UI_PROPERTY_CLICK, (int)UI_CancelLoadMenu, 0x20);
    PropertyValue kBorder;
    kBorder.m_iInteger = 5;
    pOk->SetProperty(UI_PROPERTY_BORDER, kBorder, 1);
    pOk->SetText((const char*)g_pWorldController->GetGameSettingValue(GMST_sCancel));
}

void UI_BuildSaveMenu(Element* pMenu) {   // 0x00611350
    sprintf(g_acUnknown7D5C44, (const char*)g_pWorldController->GetGameSettingValue(GMST_sSaveGameFailed));
    pMenu->TimingUpdate();
    pMenu->CreateWidget(g_idMenuSave, UI_CreatePartNonDragMenu, true);
    pMenu->SetAutoWidth(false);
    pMenu->SetAutoHeight(false);
    PropertyValue kHeight;
    kHeight.m_iInteger = 0x186;
    pMenu->SetProperty(UI_PROPERTY_HEIGHT, kHeight, 1);
    PropertyValue kWidth;
    kWidth.m_iInteger = 0x138;
    pMenu->SetProperty(UI_PROPERTY_WIDTH, kWidth, 1);
    pMenu->SetProperty(UI_PROPERTY_UNFOCUS, (int)UI_SaveEventFilter, 0x20);
    pMenu->SetProperty(UI_PROPERTY_DESTROY, (int)UI_FreeSaveMenuFiles, 8);
    pMenu->SetProperty(UI_PROPERTY_ENTER, (int)UI_SaveOverClick, 0x20);
    PropertyValue kHelp;
    kHelp.m_iInteger = UI_PROPERTY_TRUE;
    pMenu->SetProperty((Property)(unsigned short)g_idMenuMulti_uses_small_help, kHelp, 0x10);
    Element* pList = pMenu->CreateBlock((UI_ID)UI_PROPERTY_NULL, 0);
    pList->m_fWidthProportional = 1.0f;
    pList->m_fHeightProportional = 1.0f;
    PropertyValue kFlow;
    kFlow.m_iInteger = UI_PROPERTY_TOP_TO_BOTTOM;
    pList->SetProperty(UI_PROPERTY_FLOW, kFlow, 0x10);
    pList->CreateLabel(g_idMenuSave_savelabel, (const char*)g_pWorldController->GetGameSettingValue(GMST_sSaveGame), 0, 0);
    pList->CreateWidget(g_idMenuSave_SaveScroll, UI_CreatePartHorizontalScrollPane, false);
    Element* pFooter = pMenu->CreateBlock((UI_ID)UI_PROPERTY_NULL, 0);
    pFooter->m_fWidthProportional = 1.0f;
    pFooter->SetAutoHeight(true);
    PropertyValue kButtonFlow;
    kButtonFlow.m_iInteger = UI_PROPERTY_TOP_TO_BOTTOM;
    pFooter->SetProperty(UI_PROPERTY_FLOW, kButtonFlow, 0x10);
    PropertyValue kAlign;
    kAlign.m_fFloat = 1.0f;
    pFooter->SetProperty(UI_PROPERTY_ALIGN_X, kAlign, 2);
    Element* pCancel = pFooter->CreateWidget(g_idMenuSave_Cancelbutton, UI_CreatePartButton, false);
    pCancel->SetProperty(UI_PROPERTY_CLICK, (int)UI_CancelSaveMenu, 0x20);
    PropertyValue kBorder;
    kBorder.m_iInteger = 5;
    pCancel->SetProperty(UI_PROPERTY_BORDER, kBorder, 1);
    pCancel->SetText((const char*)g_pWorldController->GetGameSettingValue(GMST_sCancel));
}
