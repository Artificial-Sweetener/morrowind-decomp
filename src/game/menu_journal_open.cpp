// Opening and closing the journal menu.
#include <stdlib.h>
#include <game/audio_controller.h>
#include <game/data_handler.h>
#include <game/dialogue.h>
#include <game/iterated_list.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuJournal;                       // 0x007d3dc0
extern "C" UI_ID g_g007d3cf0;                       // 0x007d3cf0: this file's copy of MenuBook_button_close
extern "C" UI_ID g_g007d3d16;                       // 0x007d3d16: this file's copy of MenuBook_page_1
extern UI_ID g_idMenuJournal_button_bookmark_cancel_over;      // 0x007d3ce4
extern UI_ID g_idMenuJournal_button_bookmark_cancel_pressed;   // 0x007d3d30
extern UI_ID g_idMenuBook_journal_idle;             // 0x007d2aac
extern UI_ID g_idMenuBook_journal_over;             // 0x007d29d4
extern UI_ID g_idMenuBook_journal_pressed;          // 0x007d2a84
extern IteratedList* g_pMagicEntries;               // 0x007d2b14
extern int g_iBookPageWidth;                        // 0x007d2b18: working name
extern int g_iBookPageHeight;                       // 0x007d2b1c: working name
extern int g_iBookPage;                             // 0x007d2b20
extern int g_iJournalSavedPage;                     // 0x007b72cc
extern int g_iJournalTopicPage;                     // 0x007d3e1c: the topic's text
extern int g_iJournalTopicTextSize;                 // 0x007d3e20: working name
extern bool g_bJournalShowingTopic;                 // 0x007d3e24
extern bool g_bUnknown7D3E16;                       // 0x007d3e16

bool UI_HyperTextActorEvent(Element*, int, int, int, Element*);   // 0x006361b0
bool UI_HyperTextPick(Element*, int, int, int);     // 0x006416a0
bool UI_JournalPageBack(int, int, int, int);        // 0x005d6e20
bool UI_JournalPageForward(int, int, int, int);     // 0x005d6f60
bool UI_JournalLinkClick(Element*, int, int, int, Element*);   // 0x005d70c0
bool UI_RefreshListPanes(Element*, int, int, int);  // 0x005d7260
void UI_BuildJournalMenu(Element* pMenu);           // 0x005d59d0
void UI_ReplaceTreeHandlers(Element* pElement);     // 0x005d7350
void UI_OpenTopicMenu(int iActor);                  // 0x00635fa0
bool UI_RequestMenuModeOn(UI_ID id);                // 0x00595230
bool UI_RequestMenuModeOff(UI_ID id);               // 0x00595270
void UI_ScaleBookMenu(int iMenu);                   // 0x005ac520
void UI_JournalShowBookmarkButtons();               // 0x005d8130
void ShowBookPage(Element* pMenu, int iPage, int iUnknown);   // 0x005ad6f0
void UI_LayOutBookText(int iA, int iB);             // 0x005aca60
void UI_SplitBookPages(int iA);                     // 0x005ad340
void UI_ClearMagicLists();                          // 0x005ad630
void UI_CloseTopicMenu();                           // 0x00636120

static inline void SetAlignX(Element* pElement, float fAlign) { pElement->m_fAbsolutePositionAlignX = fAlign; }
static inline void SetAlignY(Element* pElement, float fAlign) { pElement->m_fAbsolutePositionAlignY = fAlign; }

static inline int UI_Width(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iWidth == (int)UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedWidth();
    return abs(pElement->m_iWidth);
}

static inline int UI_Height(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iHeight == (int)UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedHeight();
    return abs(pElement->m_iHeight);
}

inline void UI_PlayBookSound(const char* pcSound) {
    g_pDataHandler->AddSoundById(pcSound, 0, 0,
        g_pWorldController->m_pAudioController->m_ucVolumeMaster * g_pWorldController->m_pAudioController->m_ucVolumeEffects / 250,
        1.0f, 0);
}

// Opens the journal at its last entry. Needs all four of the player's menus.
// The checks return an int of which only al is meant.
void UI_ShowJournal() {
    if (!(char)g_pWorldController->m_pMenuController->IsInventoryMenuUsable()) return;
    if (!(char)g_pWorldController->m_pMenuController->IsStatsMenuUsable()) return;
    if (!(char)g_pWorldController->m_pMenuController->IsMagicMenuUsable()) return;
    if (!(char)g_pWorldController->m_pMenuController->IsMapMenuUsable()) return;
    Element* pMenu = UI_FindMenu(g_idMenuJournal);
    if (!pMenu) {
        pMenu = UI_CreateMenu(g_idMenuJournal);
        if (!UI_RestoreSavedLayout(pMenu, g_idMenuJournal, g_g007d3cf0, UI_PROPERTY_NULL)) {
            UI_BuildJournalMenu(pMenu);
        }
        pMenu->SetProperty(UI_PROPERTY_UPDATE, (int)UI_RefreshListPanes, 0x20);
        if (g_bUnknown7D3E16) {
            pMenu->PerformLayout(1);
            UI_OpenTopicMenu((int)g_pWorldController->GetMobilePlayer());
            Element* pTopicMenu = UI_FindMenu(g_idMenuTopic);
            if (pTopicMenu) {
                for (std::vector<Element*>::iterator pp = pTopicMenu->m_vChildren.begin(); pp != pTopicMenu->m_vChildren.end(); pp++) {
                    int iHandler = (*pp)->GetProperty(UI_PROPERTY_CLICK, 0x20, (int)*pp, 0).m_iInteger;
                    UI_ReplaceTreeHandlers(*pp);
                    if (iHandler == (int)UI_HyperTextActorEvent || iHandler == (int)UI_HyperTextPick) {
                        (*pp)->SetProperty(UI_PROPERTY_CLICK, (int)UI_JournalLinkClick, 0x20);
                    }
                }
            }
        }
    }
    pMenu->TimingUpdate();
    pMenu->SetProperty(UI_PROPERTY_SCROLL_UP, (int)UI_ScrollStepEvent, 0x20);
    pMenu->SetProperty(UI_PROPERTY_SCROLL_DOWN, (int)UI_ScrollStepEvent, 0x20);
    pMenu->SetProperty(UI_PROPERTY_UPDATE, (int)UI_RefreshListPanes, 0x20);
    if (!g_pWorldController->m_bFlagMenuMode) UI_RequestMenuModeOn(g_idMenuJournal);
    pMenu->SetProperty(UI_PROPERTY_BECOME_FRONT, (int)ReturnTrueHandler, 0x20);
    pMenu->SetProperty(UI_PROPERTY_SCROLL_UP, (int)UI_JournalPageBack, 0x20);
    pMenu->SetProperty(UI_PROPERTY_SCROLL_DOWN, (int)UI_JournalPageForward, 0x20);
    SetAlignX(pMenu, 0.5f);
    SetAlignY(pMenu, 0.5f);
    pMenu->PerformLayout(1);
    pMenu->TimingUpdate();
    Element* pPage = pMenu->Get58(g_g007d3d16);
    g_iBookPageWidth = UI_Width(pPage);
    g_iBookPageHeight = UI_Height(pPage);
    g_pWorldController->m_pJournalHTML->DoNothing();
    UI_LayOutBookText((int)g_pWorldController->m_pJournalHTML->GetText(), 0);
    UI_SplitBookPages(1);
    if (g_pMagicEntries && g_pMagicEntries->m_uiCount) g_iBookPage = (g_pMagicEntries->m_uiCount - 1) & 0xFFFE;
    ShowBookPage(pMenu, g_iBookPage, 1);
    ShowBookPage(pMenu, g_iBookPage + 1, 1);
    UI_JournalShowBookmarkButtons();
    Element* pOver = pMenu->Get58(g_idMenuJournal_button_bookmark_cancel_over);
    pOver->SetVisible(false);
    Element* pPressed = pMenu->Get58(g_idMenuJournal_button_bookmark_cancel_pressed);
    pPressed->SetVisible(false);
    pMenu->PerformLayout(1);
    UI_PlayBookSound("Book open");
    UI_ScaleBookMenu((unsigned short)g_idMenuJournal);
}

// Back to the entries when a topic or quest is shown, otherwise closes the menu.
bool UI_CloseJournal() {
    Element* pMenu = UI_FindMenu(g_idMenuJournal);
    if (!pMenu) return false;
    if (g_iJournalSavedPage != -1 && g_bJournalShowingTopic) {
        UI_PlayBookSound("Book page");
        free((void*)g_iJournalTopicPage);
        g_iJournalTopicTextSize = 0;
        g_iJournalTopicPage = 0;
        g_bJournalShowingTopic = false;
        Element* pIdle = pMenu->Get58(g_idMenuBook_journal_idle);
        pIdle->SetIcon("Textures\\Tx_menubook_close_idle.tga");
        pIdle->SetWidth(0x2D);
        pIdle->SetHeight(0x18);
        pIdle->SetVisible(true);
        Element* pOver = pMenu->Get58(g_idMenuBook_journal_over);
        pOver->SetIcon("Textures\\Tx_menubook_close_over.tga");
        pOver->SetWidth(0x2D);
        pOver->SetHeight(0x18);
        pOver->SetVisible(true);
        Element* pPressed = pMenu->Get58(g_idMenuBook_journal_pressed);
        pPressed->SetIcon("Textures\\Tx_menubook_close_pressed.tga");
        pPressed->SetWidth(0x2D);
        pPressed->SetHeight(0x18);
        pPressed->SetVisible(true);
        char* pcText = g_pWorldController->m_pJournalHTML->GetText();
        UI_LayOutBookText((int)pcText, 0);
        UI_SplitBookPages(1);
        g_iBookPage = g_iJournalSavedPage;
        g_iJournalSavedPage = -1;
        pMenu->TimingUpdate();
        ShowBookPage(pMenu, g_iBookPage, 1);
        ShowBookPage(pMenu, g_iBookPage + 1, 1);
        pIdle->SetVisible(true);
        pOver->SetVisible(false);
        pPressed->SetVisible(false);
        pMenu->PerformLayout(1);
        return true;
    }
    if (g_pWorldController->m_pMenuController->m_idMenuModeRequest == g_idMenuJournal) UI_RequestMenuModeOff(g_idMenuJournal);
    UI_PlayBookSound("Book close");
    pMenu = UI_FindMenu(g_idMenuJournal);
    delete pMenu;
    if (g_bUnknown7D3E16) {
        if (UI_FindMenu(g_idMenuTopic)) UI_CloseTopicMenu();
        else g_bUnknown7D3E16 = false;
    }
    UI_ClearMagicLists();
    g_pWorldController->m_pJournalHTML->DoNothing();
    return true;
}
