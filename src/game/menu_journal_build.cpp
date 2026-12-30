// Building the journal menu: the book menu with the journal's buttons and its
// bookmark. Function names are working names.
#include <stdio.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuMulti_uses_small_help;                         // 0x007d4ae8
extern UI_ID g_idMenuJournal;                                       // 0x007d3dc0
extern UI_ID g_idMenuJournal_bookmark;                              // 0x007d3dd4
extern UI_ID g_idMenuJournal_bookmark_layout;                       // 0x007d3cf4
extern UI_ID g_idMenuJournal_button_bookmark_quests_active;         // 0x007d3cf2
extern UI_ID g_idMenuJournal_button_bookmark_quests_active_idle;    // 0x007d3dfc
extern UI_ID g_idMenuJournal_button_bookmark_quests_active_over;    // 0x007d3d7c
extern UI_ID g_idMenuJournal_button_bookmark_quests_active_pressed; // 0x007d3d48
extern UI_ID g_idMenuJournal_button_bookmark_quests_all;            // 0x007d3d20
extern UI_ID g_idMenuJournal_button_bookmark_quests_all_idle;       // 0x007d3ce2
extern UI_ID g_idMenuJournal_button_bookmark_quests_all_over;       // 0x007d3cde
extern UI_ID g_idMenuJournal_button_bookmark_quests_all_pressed;    // 0x007d3de0
extern UI_ID g_idMenuJournal_button_bookmark_topics;                // 0x007d3d58
extern UI_ID g_idMenuJournal_button_bookmark_topics_idle;           // 0x007d3cee
extern UI_ID g_idMenuJournal_button_bookmark_topics_over;           // 0x007d3cb4
extern UI_ID g_idMenuJournal_button_bookmark_topics_pressed;        // 0x007d3dfa
extern UI_ID g_idMenuJournal_button_bookmark_quests;                // 0x007d3ce6
extern UI_ID g_idMenuJournal_button_bookmark_quests_idle;           // 0x007d3d50
extern UI_ID g_idMenuJournal_button_bookmark_quests_over;           // 0x007d3d98
extern UI_ID g_idMenuJournal_button_bookmark_quests_pressed;        // 0x007d3d14
extern UI_ID g_idMenuJournal_button_bookmark_cancel;                // 0x007d3d8c
extern UI_ID g_idMenuJournal_button_bookmark_cancel_idle;           // 0x007d3d1e
extern UI_ID g_idMenuJournal_button_bookmark_cancel_over;           // 0x007d3ce4
extern UI_ID g_idMenuJournal_button_bookmark_cancel_pressed;        // 0x007d3d30
// This file's copies of the book menu's ids.
extern "C" UI_ID g_g007d3da8;                                       // 0x007d3da8: MenuBook_button_take
extern "C" UI_ID g_g007d3d52;                                       // 0x007d3d52: MenuBook_button_take_idle
extern "C" UI_ID g_g007d3e08;                                       // 0x007d3e08: MenuBook_button_take_over
extern "C" UI_ID g_g007d3d1c;                                       // 0x007d3d1c: MenuBook_button_take_pressed
extern "C" UI_ID g_g007d3cec;                                       // 0x007d3cec: MenuBook_button_prev
extern "C" UI_ID g_g007d3d2a;                                       // 0x007d3d2a: MenuBook_button_next
extern "C" UI_ID g_g007d3cf0;                                       // 0x007d3cf0: MenuBook_button_close
extern bool g_bJournalShowingTopic;                                 // 0x007d3e24
extern char g_szTextures[];                                         // 0x00775a58

void UI_BuildBookMenu(Element* pMenu);              // 0x005ab6c0
bool UI_CloseJournal();                             // 0x005d6a10
bool __cdecl UI_JournalPageBack(int iA, int iB, int iC, int iD);      // 0x005d6e20
bool __cdecl UI_JournalPageForward(int iA, int iB, int iC, int iD);   // 0x005d6f60
bool UI_JournalBookmarkClick();                     // 0x005d6cc0
bool UI_ToggleJournalAllQuests(int iA, int iB, int iC, int iD, Element* pElement);   // 0x005d7c90
bool UI_ShowJournalQuests(int iA, int iB, int iC, int iD, int iE);    // 0x005d7cd0
bool UI_JournalBookmarkState(int iFirst, unsigned short usEvent);     // 0x005d7b40
bool UI_JournalTopicsBookmarkState(int iUnused, short sEvent);        // 0x005d79c0
bool UI_JournalQuestsBookmarkState(int iUnused, short sEvent);        // 0x005d7a80
bool UI_CloseJournalMenu();                         // 0x005d76a0
bool UI_BookMenuButtonState(Element* pElement, unsigned short usEvent, int iA, int iB, Element* pSource);   // 0x005ac5c0
int GetGameLanguage();                              // 0x004678f0: working name

static inline PropertyValue ValueOf(int iValue) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    return kValue;
}

static inline PropertyValue ValueOf(float fValue) {
    PropertyValue kValue;
    kValue.m_fFloat = fValue;
    return kValue;
}

void UI_BuildJournalMenu(Element* pMenu) {          // 0x005d59d0
    UI_BuildBookMenu(pMenu);
    pMenu->SetMenuID(g_idMenuJournal);
    MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
    pMenu->SetProperty((Property)(unsigned short)g_idPartHyperText_actor, (int)pPlayer, 8);
    pMenu->SetProperty((Property)(unsigned short)g_idMenuMulti_uses_small_help, ValueOf(UI_PROPERTY_TRUE), 0x10);
    g_bJournalShowingTopic = false;

    Element* pClose = pMenu->FindChild(g_g007d3cf0);
    pClose->SetProperty(UI_PROPERTY_CLICK, (int)UI_CloseJournal, 0x20);
    Element* pPrevious = pMenu->FindChild(g_g007d3cec);
    pPrevious->SetProperty(UI_PROPERTY_CLICK, (int)UI_JournalPageBack, 0x20);
    Element* pNext = pMenu->FindChild(g_g007d3d2a);
    pNext->SetProperty(UI_PROPERTY_CLICK, (int)UI_JournalPageForward, 0x20);

    // The book's take button opens the bookmark instead.
    Element* pOptions = pMenu->FindChild(g_g007d3da8);
    pOptions->SetProperty(UI_PROPERTY_CLICK, (int)UI_JournalBookmarkClick, 0x20);
    Element* pIdle = pMenu->FindChild(g_g007d3d52);
    pIdle->SetVisible(true);
    pIdle->SetHeight(24);
    Element* pOver = pMenu->FindChild(g_g007d3e08);
    pOver->SetVisible(true);
    pOver->SetHeight(24);
    Element* pPressed = pMenu->FindChild(g_g007d3d1c);
    pPressed->SetVisible(true);
    pPressed->SetHeight(24);
    int iWidth;
    switch (GetGameLanguage()) {
    default:
        iWidth = 62;
        break;
    case 2:
        iWidth = 80;
        pOptions->SetWidth(iWidth);
        break;
    }
    pOptions->SetWidth(iWidth);
    pOptions->SetHeight(24);
    pIdle->SetIcon("Textures\\Tx_menubook_options_idle.tga");
    pIdle->SetWidth(iWidth);
    pOver->SetIcon("Textures\\Tx_menubook_options_over.tga");
    pOver->SetWidth(iWidth);
    pPressed->SetIcon("Textures\\Tx_menubook_options_pressed.tga");
    pPressed->SetWidth(iWidth);

    char* pcPath = g_kThreadSafeStringBuffer.Get();
    sprintf(pcPath, "%s\\Tx_menubook_bookmark.tga", g_szTextures);
    Element* pBookmark = pMenu->CreateImage(g_idMenuJournal_bookmark, "Textures\\Tx_menubook_bookmark.tga", false);
    pBookmark->m_fImageScaleX = 1.5244f;
    pBookmark->m_fImageScaleY = 1.4086f;
    pBookmark->SetWidth(250);
    pBookmark->m_fAbsolutePositionAlignX = 0.908f;
    pBookmark->m_fAbsolutePositionAlignY = 0.0f;
    pBookmark->SetVisible(false);
    pBookmark->m_iPaddingAllSides = 8;
    pBookmark->m_iPaddingBottom = 40;
    pBookmark->m_iPaddingTop = 16;
    pBookmark->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pBookmark->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.5f), 2);

    Element* pActive = pBookmark->CreateBlock(g_idMenuJournal_button_bookmark_quests_active, false);
    pActive->m_fWidthProportional = 1.0f;
    pActive->SetAutoHeight(true);
    pActive->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.5f), 2);
    pActive->SetProperty(UI_PROPERTY_CLICK, (int)UI_ToggleJournalAllQuests, 0x20);
    pActive->SetProperty(UI_PROPERTY_IDLE, (int)UI_JournalBookmarkState, 0x20);
    pActive->SetProperty(UI_PROPERTY_OVER, (int)UI_JournalBookmarkState, 0x20);
    pActive->SetProperty(UI_PROPERTY_PRESSED, (int)UI_JournalBookmarkState, 0x20);
    Element* pActiveIdle = pActive->CreateImage(g_idMenuJournal_button_bookmark_quests_active_idle, "Textures\\Tx_menubook_quests_all_idle.tga", false);
    pActiveIdle->SetWidth(72);
    pActiveIdle->SetHeight(24);
    pActiveIdle->m_bFlagConsumeMouseEvents = false;
    Element* pActiveOver = pActive->CreateImage(g_idMenuJournal_button_bookmark_quests_active_over, "Textures\\Tx_menubook_quests_all_over.tga", false);
    pActiveOver->SetWidth(72);
    pActiveOver->SetHeight(24);
    pActiveOver->m_bFlagConsumeMouseEvents = false;
    Element* pActivePressed = pActive->CreateImage(g_idMenuJournal_button_bookmark_quests_active_pressed, "Textures\\Tx_menubook_quests_all_pressed.tga", false);
    pActivePressed->SetWidth(72);
    pActivePressed->SetHeight(24);
    pActivePressed->m_bFlagConsumeMouseEvents = false;

    Element* pAll = pBookmark->CreateBlock(g_idMenuJournal_button_bookmark_quests_all, false);
    pAll->m_fWidthProportional = 1.0f;
    pAll->SetAutoHeight(true);
    pAll->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.5f), 2);
    pAll->SetProperty(UI_PROPERTY_CLICK, (int)UI_ToggleJournalAllQuests, 0x20);
    pAll->SetProperty(UI_PROPERTY_IDLE, (int)UI_JournalBookmarkState, 0x20);
    pAll->SetProperty(UI_PROPERTY_OVER, (int)UI_JournalBookmarkState, 0x20);
    pAll->SetProperty(UI_PROPERTY_PRESSED, (int)UI_JournalBookmarkState, 0x20);
    Element* pAllIdle = pAll->CreateImage(g_idMenuJournal_button_bookmark_quests_all_idle, "Textures\\Tx_menubook_quests_active_idle.tga", false);
    pAllIdle->SetWidth(98);
    pAllIdle->SetHeight(24);
    pAllIdle->m_bFlagConsumeMouseEvents = false;
    Element* pAllOver = pAll->CreateImage(g_idMenuJournal_button_bookmark_quests_all_over, "Textures\\Tx_menubook_quests_active_over.tga", false);
    pAllOver->SetWidth(98);
    pAllOver->SetHeight(24);
    pAllOver->m_bFlagConsumeMouseEvents = false;
    Element* pAllPressed = pAll->CreateImage(g_idMenuJournal_button_bookmark_quests_all_pressed, "Textures\\Tx_menubook_quests_active_pressed.tga", false);
    pAllPressed->SetWidth(98);
    pAllPressed->SetHeight(24);
    pAllPressed->m_bFlagConsumeMouseEvents = false;

    Element* pLayout = pBookmark->CreateBlock(g_idMenuJournal_bookmark_layout, false);
    pLayout->m_fWidthProportional = 1.0f;
    pLayout->m_fHeightProportional = 1.0f;
    pLayout->m_iBorderTop = 4;

    Element* pTabs = pBookmark->CreateBlock(UI_PROPERTY_NULL, false);
    pTabs->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_LEFT_TO_RIGHT), 0x10);
    pTabs->m_fWidthProportional = 1.0f;
    pTabs->SetAutoHeight(true);
    Element* pTopics = pTabs->CreateBlock(g_idMenuJournal_button_bookmark_topics, false);
    pTopics->m_fWidthProportional = 1.0f;
    pTopics->SetAutoHeight(true);
    pTopics->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.5f), 2);
    pTopics->SetProperty(UI_PROPERTY_CLICK, (int)UI_CloseJournalMenu, 0x20);
    pTopics->SetProperty(UI_PROPERTY_IDLE, (int)UI_JournalTopicsBookmarkState, 0x20);
    pTopics->SetProperty(UI_PROPERTY_OVER, (int)UI_JournalTopicsBookmarkState, 0x20);
    pTopics->SetProperty(UI_PROPERTY_PRESSED, (int)UI_JournalTopicsBookmarkState, 0x20);
    Element* pTopicsIdle = pTopics->CreateImage(g_idMenuJournal_button_bookmark_topics_idle, "Textures\\Tx_menubook_topics_idle.tga", false);
    pTopicsIdle->SetWidth(55);
    pTopicsIdle->SetHeight(24);
    pTopicsIdle->m_bFlagConsumeMouseEvents = false;
    Element* pTopicsOver = pTopics->CreateImage(g_idMenuJournal_button_bookmark_topics_over, "Textures\\Tx_menubook_topics_over.tga", false);
    pTopicsOver->SetWidth(55);
    pTopicsOver->SetHeight(24);
    pTopicsOver->m_bFlagConsumeMouseEvents = false;
    Element* pTopicsPressed = pTopics->CreateImage(g_idMenuJournal_button_bookmark_topics_pressed, "Textures\\Tx_menubook_topics_pressed.tga", false);
    pTopicsPressed->SetWidth(55);
    pTopicsPressed->SetHeight(24);
    pTopicsPressed->m_bFlagConsumeMouseEvents = false;

    Element* pQuests = pTabs->CreateBlock(g_idMenuJournal_button_bookmark_quests, false);
    pQuests->m_fWidthProportional = 1.0f;
    pQuests->SetAutoHeight(true);
    pQuests->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.5f), 2);
    pQuests->SetProperty(UI_PROPERTY_CLICK, (int)UI_ShowJournalQuests, 0x20);
    pQuests->SetProperty(UI_PROPERTY_IDLE, (int)UI_JournalQuestsBookmarkState, 0x20);
    pQuests->SetProperty(UI_PROPERTY_OVER, (int)UI_JournalQuestsBookmarkState, 0x20);
    pQuests->SetProperty(UI_PROPERTY_PRESSED, (int)UI_JournalQuestsBookmarkState, 0x20);
    Element* pQuestsIdle = pQuests->CreateImage(g_idMenuJournal_button_bookmark_quests_idle, "Textures\\Tx_menubook_quests_idle.tga", false);
    pQuestsIdle->SetWidth(55);
    pQuestsIdle->SetHeight(24);
    pQuestsIdle->m_bFlagConsumeMouseEvents = false;
    Element* pQuestsOver = pQuests->CreateImage(g_idMenuJournal_button_bookmark_quests_over, "Textures\\Tx_menubook_quests_over.tga", false);
    pQuestsOver->SetWidth(55);
    pQuestsOver->SetHeight(24);
    pQuestsOver->m_bFlagConsumeMouseEvents = false;
    Element* pQuestsPressed = pQuests->CreateImage(g_idMenuJournal_button_bookmark_quests_pressed, "Textures\\Tx_menubook_quests_pressed.tga", false);
    pQuestsPressed->SetWidth(55);
    pQuestsPressed->SetHeight(24);
    pQuestsPressed->m_bFlagConsumeMouseEvents = false;

    Element* pCancel = pBookmark->CreateBlock(g_idMenuJournal_button_bookmark_cancel, false);
    pCancel->m_fWidthProportional = 1.0f;
    pCancel->SetAutoHeight(true);
    pCancel->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.5f), 2);
    pCancel->SetProperty(UI_PROPERTY_CLICK, (int)UI_JournalBookmarkClick, 0x20);
    pCancel->SetProperty(UI_PROPERTY_IDLE, (int)UI_BookMenuButtonState, 0x20);
    pCancel->SetProperty(UI_PROPERTY_OVER, (int)UI_BookMenuButtonState, 0x20);
    pCancel->SetProperty(UI_PROPERTY_PRESSED, (int)UI_BookMenuButtonState, 0x20);
    int iCancelWidth;
    switch (GetGameLanguage()) {
    default:
        iCancelWidth = 55;
        break;
    case 2:
        iCancelWidth = 80;
        break;
    }
    Element* pCancelIdle = pCancel->CreateImage(g_idMenuJournal_button_bookmark_cancel_idle, "Textures\\Tx_menubook_cancel_idle.tga", false);
    pCancelIdle->SetWidth(iCancelWidth);
    pCancelIdle->SetHeight(24);
    pCancelIdle->m_bFlagConsumeMouseEvents = false;
    Element* pCancelOver = pCancel->CreateImage(g_idMenuJournal_button_bookmark_cancel_over, "Textures\\Tx_menubook_cancel_over.tga", false);
    pCancelOver->SetWidth(iCancelWidth);
    pCancelOver->SetHeight(24);
    pCancelOver->m_bFlagConsumeMouseEvents = false;
    Element* pCancelPressed = pCancel->CreateImage(g_idMenuJournal_button_bookmark_cancel_pressed, "Textures\\Tx_menubook_cancel_pressed.tga", false);
    pCancelPressed->SetWidth(iCancelWidth);
    pCancelPressed->SetHeight(24);
    pCancelPressed->m_bFlagConsumeMouseEvents = false;

    pMenu->PerformLayout(1);
    pMenu->TimingUpdate();
    pIdle->SetVisible(true);
    pOver->SetVisible(false);
    pPressed->SetVisible(false);
    pMenu->PerformLayout(1);
}
