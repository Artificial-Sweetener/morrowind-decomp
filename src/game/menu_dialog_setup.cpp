// Building the dialogue menu and installing its handlers. Function names are
// working names.
#include <game/menu_dialog.h>

extern UI_ID g_idMenuDialog_answer_mode;            // 0x007d3518
extern UI_ID g_idMenuDialog_button_bye;             // 0x007d34c2
extern UI_ID g_idMenuDialog_button_persuasion;      // 0x007d3528
extern UI_ID g_idMenuDialog_button_services;        // 0x007d34ec
extern UI_ID g_idMenuDialog_button_topics;          // 0x007d3520
extern UI_ID g_idPartDragMenu_main;
extern UI_ID g_idPartDragMenu_on_end_resize;        // 0x007d7a2c
extern UI_ID g_idPartFillbar_blue;
extern UI_ID g_idPartFillbar_current;
extern UI_ID g_idPartFillbar_green;
extern UI_ID g_idPartFillbar_max;
extern UI_ID g_idPartFillbar_red;
extern UI_ID g_idPartScrollPane_hide_if_unneeded;   // 0x007d81a4
// Both set while the menu is built.
extern bool g_bUnknown7B2CB4;                       // 0x007b2cb4
extern bool g_bUnknown7B2CB5;                       // 0x007b2cb5

extern "C" void UI_CreatePartButton();              // 0x00639420
extern "C" void UI_CreatePartDragMenu(Element* pElement);   // 0x0063b5e0
extern "C" void UI_CreatePartFillbar(void*);
extern "C" void UI_CreatePartHorizontalScrollPane();   // 0x00648fd0
int GetGameLanguage();                              // 0x004678f0: working name
void UI_DialogResize();                             // 0x005bfdf0
void UI_DialogReflow();                             // 0x005bfcc0
void UI_DialogDestroy();                            // 0x005be610: working name
void UI_DialogVisibility();                         // 0x005be660: working name
void UI_DialogKey();                                // 0x00727b50: working name
void UI_DialogScroll();                             // 0x005bfb10: working name

void __cdecl UI_SetupDialogMenu(Element* pMenu) {   // 0x005bdc20
    if (!UI_RestoreSavedLayout(pMenu, g_idMenuDialog, g_idMenuDialog_button_topics, (short)g_idMenuDialog_button_services,
                      (short)g_idMenuDialog_button_persuasion, (short)g_idMenuDialog_scroll_pane,
                      (short)g_idMenuDialog_button_bye, UI_PROPERTY_NULL)) {
        UI_BuildDialogMenu(pMenu);
    }
    pMenu->SetProperty((Property)(unsigned short)g_idPartDragMenu_on_end_resize, (int)UI_DialogResize, 0x20);
    pMenu->SetProperty(UI_PROPERTY_UPDATE, (int)UI_DialogReflow, 0x20);
    pMenu->SetProperty(UI_PROPERTY_DESTROY, (int)UI_DialogDestroy, 8);
    pMenu->SetProperty(UI_PROPERTY_UNFOCUS, (int)UI_DialogVisibility, 0x20);
    pMenu->SetProperty(UI_PROPERTY_LEAVE_MENU_MODE, (int)UI_DialogKey, 0x20);
    pMenu->SetProperty(UI_PROPERTY_SCROLL_UP, (int)UI_DialogScroll, 0x20);
    pMenu->SetProperty(UI_PROPERTY_SCROLL_DOWN, (int)UI_DialogScroll, 0x20);
    Element* pBye = pMenu->Get58(g_idMenuDialog_button_bye);
    pBye->SetProperty(UI_PROPERTY_CLICK, (int)UI_DialogueByeClick, 0x20);
    Element* pBar = pMenu->Get58(g_idPartScrollPane_vert_scrollbar);
    PropertyValue kHide;
    kHide.m_iInteger = UI_PROPERTY_FALSE;
    pBar->SetProperty((Property)(unsigned short)g_idPartScrollPane_hide_if_unneeded, kHide, 0x10);
    pMenu->Get58(g_idPartScrollPane_outer_frame);
    Element* pPane = pMenu->Get58(g_idPartScrollPane_pane);
    pPane->SetAutoWidth(false);
    PropertyValue kOff;
    kOff.m_iInteger = UI_PROPERTY_TRUE;
    pPane->SetProperty(UI_PROPERTY_WRAP_TEXT, kOff, 0x10);
}

static inline void SetFixedWidth(Element* pElement, int iWidth) {
    if (pElement->m_iMaxWidth != iWidth) pElement->m_bFlagSizeChanged = true;
    pElement->m_iMaxWidth = iWidth;
}

// A line across the list, hidden until UI_UpdateTopicsList shows it.
#define ADD_DIVIDER(pList, id) { \
    Element* pDivider = (pList)->CreateImage(id, "Textures\\menu_divider.tga", false); \
    pDivider->m_bFlagExtendImageToBounds = true; \
    pDivider->m_fWidthProportional = 1.0f; \
    pDivider->m_iBorderAllSides = 8; \
    pDivider->SetVisible(false); \
}

// A service in the list, hidden until UI_UpdateTopicsList finds it is offered.
#define ADD_SERVICE(pList, id, eNameSetting, pfnClick) { \
    Element* pService = (pList)->CreateWidget(id, (int)UI_CreatePartTextSelect, 0); \
    pService->SetText((const char*)g_pWorldController->GetGameSettingValue(eNameSetting)); \
    pService->SetProperty(UI_PROPERTY_CLICK, (int)pfnClick, 0x20); \
    pService->SetVisible(false); \
}

// Lays out the menu: the text on the left; on the right the disposition bar,
// the list of services and topics, and "Goodbye".
void UI_BuildDialogMenu(Element* pMenu) {
    g_bUnknown7B2CB4 = true;
    g_bUnknown7B2CB5 = true;
    Element* pParent = pMenu->m_pParent;
    pMenu->ReleaseContents(1);
    pMenu->Reinitialize();
    pMenu->ReattachToParent(pParent);
    pMenu->TimingUpdate();
    pMenu->CreateWidget(g_idMenuDialog, (int)UI_CreatePartDragMenu, 1);
    UI_SetStandardProperty(pMenu, UI_PROPERTY_WIDTH, 275, 1);
    UI_SetStandardProperty(pMenu, UI_PROPERTY_HEIGHT, 350, 1);
    UI_SetIntegerOf(pMenu, g_idMenuDialog_answer, -1);
    UI_SetStandardProperty(pMenu, UI_PROPERTY_SAVABLE_MENU, UI_PROPERTY_TRUE, UI_PROPERTY_TYPE_PROPERTY);
    Element* pMain = pMenu->FindChild(g_idPartDragMenu_main);
    UI_SetStandardProperty(pMain, UI_PROPERTY_FLOW, UI_PROPERTY_TOP_TO_BOTTOM, UI_PROPERTY_TYPE_PROPERTY);
    Element* pBlock = pMain->CreateBlock(UI_PROPERTY_NULL, false);
    pBlock->m_fWidthProportional = 1.0f;
    pBlock->m_fHeightProportional = 1.0f;
    Element* pScroll = pBlock->CreateWidget(g_idMenuDialog_scroll_pane, (int)UI_CreatePartHorizontalScrollPane, 0);
    pScroll->m_fWidthProportional = 1.0f;
    pScroll->m_fHeightProportional = 1.0f;
    pScroll->m_iBorderAllSides = 4;
    pScroll->m_iPaddingAllSides = 4;
    Element* pColumn = pBlock->CreateBlock(UI_PROPERTY_NULL, false);
    pColumn->SetAutoWidth(true);
    pColumn->m_fHeightProportional = 1.0f;
    UI_SetStandardProperty(pColumn, UI_PROPERTY_FLOW, UI_PROPERTY_TOP_TO_BOTTOM, UI_PROPERTY_TYPE_PROPERTY);
    Element* pBar = pColumn->CreateWidget(g_idMenuDialog_disposition, (int)UI_CreatePartFillbar, 0);
    UI_SetIntegerOf(pBar, g_idPartFillbar_max, 100);
    UI_SetIntegerOf(pBar, g_idPartFillbar_current, 50);
    PropertyValue kRed;
    kRed.m_fFloat = UI_GetColorRed(UI_PROPERTY_MAGIC_COLOR);
    pBar->SetProperty((Property)(unsigned short)g_idPartFillbar_red, kRed, 2);
    float fGreen = UI_GetColorGreen(UI_PROPERTY_MAGIC_COLOR);
    PropertyValue kGreen;
    kGreen.m_fFloat = fGreen;
    pBar->SetProperty((Property)(unsigned short)g_idPartFillbar_green, kGreen, 2);
    float fBlue = UI_GetColorBlue(UI_PROPERTY_MAGIC_COLOR);
    PropertyValue kBlue;
    kBlue.m_fFloat = fBlue;
    pBar->SetProperty((Property)(unsigned short)g_idPartFillbar_blue, kBlue, 2);
    pBar->m_fWidthProportional = 1.0f;
    pBar->SetHeight(19);
    pBar->m_iBorderAllSides = 4;
    int iWidth = 166;
    if (GetGameLanguage() == 2) {
        iWidth = 210;
    } else if (GetGameLanguage() == 1) {
        iWidth = 166;
    }
    Element* pTopics = pColumn->CreateWidget(g_idMenuDialog_topics_pane, (int)UI_CreatePartHorizontalScrollPane, 0);
    pTopics->m_fWidthProportional = -1.0f;
    pTopics->SetWidth(iWidth);
    SetFixedWidth(pTopics, iWidth);
    pTopics->m_fHeightProportional = 1.0f;
    pTopics->m_iBorderAllSides = 4;
    pTopics->m_iPaddingAllSides = 4;
    Element* pPane = pTopics->FindChild(g_idPartScrollPane_pane);
    SetFixedWidth(pPane, iWidth - 16);
    ADD_DIVIDER(pTopics, g_idMenuDialog_answer_mode)
    ADD_SERVICE(pTopics, g_idMenuDialog_persuasion, GMST_sPersuasion, UI_DialoguePersuasionClick)
    ADD_SERVICE(pTopics, g_idMenuDialog_service_barter, GMST_sBarter, UI_DialogueBarterClick)
    ADD_SERVICE(pTopics, g_idMenuDialog_service_repair, GMST_sRepair, UI_DialogueRepairClick)
    ADD_SERVICE(pTopics, g_idMenuDialog_service_spells, GMST_sSpells, UI_DialogueSpellsClick)
    ADD_SERVICE(pTopics, g_idMenuDialog_service_training, GMST_sTraining, UI_DialogueTrainingClick)
    ADD_SERVICE(pTopics, g_idMenuDialog_service_travel, GMST_sTravel, UI_DialogueTravelClick)
    ADD_SERVICE(pTopics, g_idMenuDialog_service_spellmaking, GMST_sSpellmaking, UI_DialogueSpellmakingClick)
    ADD_SERVICE(pTopics, g_idMenuDialog_service_enchanting, GMST_sEnchanting, UI_DialogueEnchantingClick)
    ADD_SERVICE(pTopics, g_idMenuDialog_service_companion, GMST_sCompanionShare, UI_DialogueShareClick)
    ADD_DIVIDER(pTopics, g_idMenuDialog_divider)
    Element* pBye = pColumn->CreateWidget(g_idMenuDialog_button_bye, (int)UI_CreatePartButton, 0);
    pBye->m_fWidthProportional = 1.0f;
    pBye->m_iBorderAllSides = 4;
    pBye->SetText((const char*)g_pWorldController->GetGameSettingValue(GMST_sGoodbye));
    g_bUnknown7B2CB4 = false;
    g_bUnknown7B2CB5 = false;
}
