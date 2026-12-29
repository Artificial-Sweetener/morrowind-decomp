// UI handlers that save menu geometry, react to menu events and refresh
// state. Function names are working names unless a
// header already has them.
#include <stdlib.h>
#include <string.h>
#include <game/actor.h>
#include <game/audio_controller.h>
#include <game/class.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/inventory_data.h>
#include <game/iterated_list.h>
#include <game/menu_dialog.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/ui.h>
#include <game/world_controller.h>

#pragma intrinsic(abs, memset)

static inline int WidthOf(Element* p) {
    if (p->m_pParent && p->m_iWidth == UI_PROPERTY_INHERIT) return p->m_pParent->GetResolvedWidth();
    return abs(p->m_iWidth);
}
static inline int HeightOf(Element* p) {
    if (p->m_pParent && p->m_iHeight == UI_PROPERTY_INHERIT) return p->m_pParent->GetResolvedHeight();
    return abs(p->m_iHeight);
}

#pragma auto_inline(off)
bool UI_SaveMenuGeometry(Element* pSource, int iFirst, int iSecond, int iThird, Element* pLast) {   // 0x0063d760
    Element* pMenu = pSource->GetTopLevelParent();
    pMenu->SetProperty(UI_PROPERTY_MOVED_WIDTH, WidthOf(pMenu), 1);
    pMenu->SetProperty(UI_PROPERTY_MOVED_HEIGHT, HeightOf(pMenu), 1);
    pMenu->SetProperty(UI_PROPERTY_MOVED_X, pMenu->m_iPositionX, 1);
    PropertyValue kY;
    kY.m_iInteger = pMenu->m_iPositionY;
    pMenu->SetProperty(UI_PROPERTY_MOVED_Y, kY, 1);
    PropertyValue kValue;
    kValue.m_iInteger = UI_PROPERTY_FALSE;
    pMenu->SetProperty(UI_PROPERTY_MENU_IS_HOME, kValue, 0x10);
    UI_SaveMenuPosition(pMenu, 0);
    return true;
}
#pragma auto_inline(on)

const int CLASS_SKILL_PAIRS = 5;    // of a minor and a major skill

extern int g_aiUnusedSkills[];                  // 0x007d7098

void UI_ListUnusedSkills() {                    // 0x0062cdf0
    Class* pClass = g_pWorldController->GetMobilePlayer()->GetNPCInstance()->GetClass();
    int (*paiPairs)[2] = (int(*)[2])pClass->m_aiSkills;
    char acUsed[SKILL_COUNT];
    memset(acUsed, 1, sizeof(acUsed));
    for (int i = 0; i < CLASS_SKILL_PAIRS; i++) {
        acUsed[paiPairs[i][0]] = 0;
        acUsed[paiPairs[i][1]] = 0;
    }
    int iCount = 0;
    for (int j = 0; j < SKILL_COUNT; j++) {
        if (acUsed[j]) g_aiUnusedSkills[iCount++] = j;
    }
}

extern UI_ID g_idPartParagraphInput_scroll_pane;               // 0x007d7f98
extern UI_ID g_idPartParagraphInput_text_input;            // 0x007d7f60
bool __cdecl UI_ScrollPaneReflow(Element* pElement, int iProperty, int iFirst, int iSecond, Element* pSource);   // 0x00649360

bool UI_ActivateOption(Element* pSource, int iKey, int iFirst, int iSecond, Element* pLast) {   // 0x00645090
    Element* pMenu = pSource->GetTopLevelParent();
    Element* pTarget = pSource->Get58(g_idPartParagraphInput_scroll_pane);
    bool bHandled = UI_ScrollPaneReflow(pTarget, UI_PROPERTY_NULL, iFirst, iSecond, pTarget);
    if (bHandled && (short)iKey == UI_PROPERTY_UPDATE) {
        Element* pButton = pSource->Get58(g_idPartParagraphInput_text_input);
        PropertyValue kBusy;
        kBusy.m_iInteger = UI_PROPERTY_TRUE;
        pMenu->SetProperty(UI_PROPERTY_UPDATE_DISABLE, kBusy, 0x10);
        pMenu->TimingUpdate();
        pButton->m_bFlagContentChanged = true;
        pMenu->PerformLayout(1);
        PropertyValue kDone;
        kDone.m_iInteger = UI_PROPERTY_FALSE;
        pMenu->SetProperty(UI_PROPERTY_UPDATE_DISABLE, kDone, 0x10);
        if (UI_IsElementOnTop(pMenu)) g_pWorldController->m_pMenuController->m_pMenuInputController->m_pTextInputFocus = pButton;
    }
    return bHandled;
}

extern bool g_bKeepServiceActor;                   // 0x007d32d4
extern UI_ID g_idMenuServiceWindow;             // 0x007d6f1e
extern UI_ID g_idMenuClassMessage;                  // 0x007d2dcc
void __cdecl UI_FinishBirthSignMenu(int iA, int iB, int iC, int iD, int iE);   // 0x005a9150
void __cdecl UI_CloseStatReview();                    // 0x0062cda0
void __cdecl UI_OpenStatReviewMenu();                    // 0x0062cd30
static inline MenuInputController* GetMenuInput() { return g_pWorldController->m_pMenuController->m_pMenuInputController; }

static inline void DestroyClassMessage() {
    Element* pMenu = UI_FindMenu(g_idMenuClassMessage);
    if (pMenu) delete pMenu;
}

bool UI_CloseClassMessage(int iA, int iB, int iC, int iD, int iE) {   // 0x005b1600
    g_bKeepServiceActor = false;
    if (GetMenuInput()->m_bChargenClassDone) {
        if (UI_FindMenu(g_idMenuServiceWindow)) {
            UI_FinishBirthSignMenu(iA, iB, iC, iD, iE);
            UI_CloseStatReview();
            UI_OpenStatReviewMenu();
        } else {
            UI_OpenBirthSignMenu();
        }
    } else {
        UI_RequestMenuModeOff(g_idMenuClassMessage);
    }
    DestroyClassMessage();
    if (!GetMenuInput()->m_bChargenClassDone) GetMenuInput()->m_bChargenClassDone = true;
    return true;
}

extern IteratedList* g_pMagicEntries;           // 0x007d2b14
extern int g_iBookPage;                         // 0x007d2b20
extern UI_ID g_idMenuBook;                      // 0x007d2a18
void __cdecl ShowBookPage(Element* pMenu, int iPage, int iFlag);   // 0x005ad6f0
static inline void PlayPageSound(const char* pcSoundID) {
    g_pDataHandler->AddSoundById(pcSoundID, 0, 0,
        g_pWorldController->m_pAudioController->m_ucVolumeEffects * g_pWorldController->m_pAudioController->m_ucVolumeMaster / 250, 1.0f, 0);
}

bool UI_BookNextPage() {                        // 0x005ac970
    if (g_pMagicEntries && (unsigned int)(g_iBookPage + 2) < g_pMagicEntries->m_uiCount) {
        g_iBookPage += 2;
        Element* pMenu = UI_FindMenu(g_idMenuBook);
        pMenu->TimingUpdate();
        ShowBookPage(pMenu, g_iBookPage, 0);
        ShowBookPage(pMenu, g_iBookPage + 1, 0);
        PlayPageSound("Book page2");
        pMenu->PerformLayout(1);
    }
    return true;
}

void QuestionAnswered();                        // 0x005fe6a0
struct AskingGame {
    char m_pad00[0xE6];
    bool m_bUnknownE6;                          // +0xE6
};
extern AskingGame* g_pAskingGame;               // 0x007c67dc

bool UI_AskBeforeLeaving() {                    // 0x005fe070
    g_pAskingGame->m_bUnknownE6 = true;
    UI_ShowQuestionBox("What type of QuickStart?", "Menu Quick Start", "Random Quick Start", "Cancel", 0);
    Element* pMenu = UI_FindMenu(g_idMenuMessage);
    pMenu->SetProperty((Property)(unsigned short)g_idMenuMessage_on_result, (int)QuestionAnswered, 0x20);
    return true;
}

extern UI_ID g_idMenuScroll;                // 0x007d5e38
extern class Reference* g_pScrollReference;           // 0x007d5ef4: the scroll being read
extern bool g_bUnknown7D5EF0;                    // 0x007d5ef0
bool __cdecl CancelDeferredCall(int iA, int iB, int iC, int iD, int iE);   // 0x005d25b0
void UI_ClearMagicLists();                      // 0x005ad630

bool UI_CloseScroll() {                     // 0x00613a60
    UI_FindMenu(g_idMenuInventory);
    CancelDeferredCall(0, 0, 0, 0, 0);
    if (g_pScrollReference || g_bUnknown7D5EF0) {
        UI_RequestMenuModeOff(g_idMenuScroll);
    }
    g_pScrollReference = 0;
    g_bUnknown7D5EF0 = false;
    Element* pMenu = UI_FindMenu(g_idMenuScroll);
    if (pMenu) delete pMenu;
    g_pScrollReference = 0;
    UI_ClearMagicLists();
    PlayPageSound("Scroll");
    return true;
}

extern UI_ID g_idMenuSetValues;                   // 0x007d6474
extern UI_ID g_idMenuSetValues_effectBrick;              // 0x007d64ec
void __cdecl TES3_UI_UpdateSpellmakingMenu();                    // 0x00622020
void __cdecl TES3_UI_UpdateEnchantingMenu();                    // 0x005c3840

bool UI_CloseSetValues() {                      // 0x0061c830
    Element* pOwner = UI_FindMenu(g_idMenuSetValues);
    Element* pSelect = UI_FindMenu(g_idMenuSpellmaking);
    Element* pOther = UI_FindMenu(g_idMenuEnchantment);
    if (pOwner) {
        (pSelect ? pSelect : pOther)->TimingUpdate();
        PropertyKey kKey = *(PropertyKey*)&g_idMenuSetValues_effectBrick;
        Element* pPopup = (Element*)pOwner->GetProperty(kKey, 8, 0, 0).m_pPointer;
        if (pPopup) delete pPopup;
        TES3_UI_UpdateSpellmakingMenu();
        TES3_UI_UpdateEnchantingMenu();
        if (pSelect) pSelect->PerformLayout(1);
        else pOther->PerformLayout(1);
        Element* pMenu = UI_FindMenu(g_idMenuSetValues);
        if (pMenu) {
            UI_SaveMenuPosition(pMenu, 0);
            delete pMenu;
        }
    }
    return true;
}

extern UI_ID g_idMenuContents_ObjectRefr;       // 0x007d3048
extern void* g_pContentsUnknown;                // 0x007d317c
void __cdecl UI_ReportContentsTheft();                    // 0x005b7c50
void UI_CloseContentsMenu() {                   // 0x005b46b0
    Element* pMenu = UI_FindMenu(g_idMenuContents);
    if (pMenu) {
        if (g_pContentsUnknown) UI_ReportContentsTheft();
        Element* pOpen = UI_FindMenu(g_idMenuContents);
        UI_SaveMenuPosition(pOpen, 0);
        PropertyKey kKey = *(PropertyKey*)&g_idMenuContents_ObjectRefr;
        Reference* pReference = (Reference*)pOpen->GetProperty(kKey, 8, 0, 0).m_pPointer;
        if (pReference->m_pBaseObject->m_kObjectType.Get() == OBJECT_TYPE_CONTAINER) {
            ((Actor*)pReference->m_pBaseObject)->OnCloseInventory(pReference, 0);
        }
        g_pWorldController->m_pInventoryData->ClearIcons(4);
        UI_RequestMenuModeOff(g_idMenuContents);
        if (pOpen) DebugTrace(pOpen, UI_GetIDName(g_idMenuContents));
        delete pMenu;
    }
}

bool UI_ClickDialogTopic(const char* pcOwner, int iFirst, int iSecond, int iThird, Element* pSource) {   // 0x005bfab0
    if (*pcOwner == 'X' && pSource->m_cTag == 'X') {
        PropertyKey kKey;
        kKey.m_id = g_idPartHyperText_dialog;
        Dialogue* pTopic = (Dialogue*)pSource->GetProperty(kKey, 8, 0, 0).m_pPointer;
        UI_SelectDialogueLink(g_pDialogueActor, pTopic);
    } else {
        DebugTrace("@#$ DANGER WILL ROBINSON! Bad target pointer in MenuDialog::OnClickTopic!");
    }
    return true;
}
