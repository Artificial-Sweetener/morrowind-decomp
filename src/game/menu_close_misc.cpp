// Menu close handlers: the input-save menu, and the journal menu.
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuInputSave;                 // 0x007d381c
extern UI_ID g_idMenuJournal;                   // 0x007d3dc0

void UI_CloseSaveMenu();   // 0x00611600
void UI_ShowOptionsMenu();   // 0x005feb30
void __cdecl UI_JournalShowBookmarkButtons();   // 0x005d8130
void UI_ShowJournalTopicLetters();   // 0x005d76e0

bool UI_CloseInputSaveMenu() {
    g_pWorldController->m_pMenuController->m_pMenuInputController->m_pTextInputFocus = 0;
    Element* pMenu = UI_FindMenu(g_idMenuInputSave);
    if (pMenu) {
        delete pMenu;
    }
    g_bSaveTooltipOff = false;
    UI_CloseSaveMenu();
    UI_ShowOptionsMenu();
    return true;
}

bool UI_CloseJournalMenu() {
    Element* pMenu = UI_FindMenu(g_idMenuJournal);
    bool bHadRequest = pMenu->m_iUpdateReqTimestamp != 0;
    pMenu->TimingUpdate();
    g_bJournalShowsQuests = false;
    UI_JournalShowBookmarkButtons();
    UI_ShowJournalTopicLetters();
    if (!bHadRequest && pMenu->m_iUpdateReqTimestamp) pMenu->PerformLayout(1);
    return true;
}
