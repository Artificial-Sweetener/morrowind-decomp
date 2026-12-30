// Opening the book menu, scaling its model to the view and showing the state of
// its buttons. Function names are working names.
#include <stdlib.h>
#include <ni/NiAVObject.h>
#include <ni/NiPoint3.h>
#include <game/audio_controller.h>
#include <game/data_handler.h>
#include <game/node_transform.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuBook;                                          // 0x007d2a18
extern UI_ID g_idMenuBook_page_1;                                   // 0x007d2a4a
extern UI_ID g_idMenuBook_page_2;                                   // 0x007d2a4c
extern UI_ID g_idMenuBook_button_take;                              // 0x007d2a1a
extern UI_ID g_idMenuBook_button_take_idle;                         // 0x007d29c8
extern UI_ID g_idMenuBook_button_take_over;                         // 0x007d29ca
extern UI_ID g_idMenuBook_button_take_pressed;                      // 0x007d29e4
extern UI_ID g_idMenuBook_button_prev;                              // 0x007d29da
extern UI_ID g_idMenuBook_button_prev_idle;                         // 0x007d2ab4
extern UI_ID g_idMenuBook_button_prev_over;                         // 0x007d29d8
extern UI_ID g_idMenuBook_button_prev_pressed;                      // 0x007d2afc
extern UI_ID g_idMenuBook_button_next;                              // 0x007d29f6
extern UI_ID g_idMenuBook_button_next_idle;                         // 0x007d2a20
extern UI_ID g_idMenuBook_button_next_over;                         // 0x007d29f4
extern UI_ID g_idMenuBook_button_next_pressed;                      // 0x007d2ad4
extern UI_ID g_idMenuBook_button_close;                             // 0x007d2a48
extern UI_ID g_idMenuBook_journal_idle;                             // 0x007d2aac
extern UI_ID g_idMenuBook_journal_over;                             // 0x007d29d4
extern UI_ID g_idMenuBook_journal_pressed;                          // 0x007d2a84
extern UI_ID g_idMenuJournal_button_bookmark_cancel;                // 0x007d3d8c
extern UI_ID g_idMenuJournal_button_bookmark_cancel_idle;           // 0x007d3d1e
extern UI_ID g_idMenuJournal_button_bookmark_cancel_over;           // 0x007d3ce4
extern UI_ID g_idMenuJournal_button_bookmark_cancel_pressed;        // 0x007d3d30
extern UI_ID g_idMenuJournal_button_bookmark_topics;                // 0x007d3d58
extern UI_ID g_idMenuJournal_button_bookmark_topics_idle;           // 0x007d3cee
extern UI_ID g_idMenuJournal_button_bookmark_topics_over;           // 0x007d3cb4
extern UI_ID g_idMenuJournal_button_bookmark_topics_pressed;        // 0x007d3dfa
extern UI_ID g_idMenuJournal_button_bookmark_quests;                // 0x007d3ce6
extern UI_ID g_idMenuJournal_button_bookmark_quests_idle;           // 0x007d3d50
extern UI_ID g_idMenuJournal_button_bookmark_quests_over;           // 0x007d3d98
extern UI_ID g_idMenuJournal_button_bookmark_quests_pressed;        // 0x007d3d14
extern int g_iBookPageWidth;                    // 0x007d2b18: working name
extern int g_iBookPageHeight;                   // 0x007d2b1c: working name
extern int g_iBookPage;                         // 0x007d2b20
extern Reference* g_pBookReference;             // 0x007d2b24

void UI_BuildBookMenu(Element* pMenu);          // 0x005ab6c0: working name
bool UI_BookPreviousPage();                     // 0x005ac8c0
bool UI_BookNextPage();                         // 0x005ac970
void __cdecl UI_LayOutBookText(int iA, int iB);   // 0x005aca60
void __cdecl UI_SplitBookPages(int iA);         // 0x005ad340
void __cdecl ShowBookPage(Element* pMenu, int iPage, int iUnknown);   // 0x005ad6f0

static inline int GetWidthOf(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iWidth == UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedWidth();
    return abs(pElement->m_iWidth);
}

static inline int GetHeightOf(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iHeight == UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedHeight();
    return abs(pElement->m_iHeight);
}

static inline void ScaleMenuToView(int iMenu) {
    // 0x80B4 stands for the book menu itself.
    if ((unsigned short)iMenu == 0x80B4) iMenu = (unsigned short)g_idMenuBook;
    Element* pMenu = UI_FindMenu((UI_ID)iMenu);
    if (pMenu) {
        NiAVObject* pNode = pMenu->m_pSceneNode;
        NodeTransform* pTransform = (NodeTransform*)pNode;
        NiPoint3 kPosition;
        kPosition.x = pTransform->m_kLocalPosition.x;
        kPosition.y = pTransform->m_kLocalPosition.y;
        kPosition.z = pTransform->m_kLocalPosition.z;
        float fScale = 640.0f / (g_pWorldController->m_iViewWidth * 0.9f);
        PropertyValue kScale;
        kScale.m_fFloat = fScale;
        pMenu->SetProperty(UI_PROPERTY_CURSOR_SCALE, kScale, 2);
        kPosition.y = (fScale - 1.0f) * g_pWorldController->m_fProjectionDistance;
        pTransform->m_kLocalPosition = kPosition;
        pNode->Update(0.0f, false, true);
    }
}

void UI_ScaleBookMenu(int iMenu) {              // 0x005ac520
    ScaleMenuToView(iMenu);
}

// Opens the book menu on the given text.
void UI_ShowBookMenu(const char* pcText) {      // 0x005ac2a0
    Element* pMenu = UI_FindMenu(g_idMenuBook);
    if (!pMenu) {
        pMenu = UI_CreateMenu(g_idMenuBook);
        if (!UI_RestoreSavedLayout(pMenu, g_idMenuBook, g_idMenuBook_page_1, (short)g_idMenuBook_page_2, UI_PROPERTY_NULL)) {
            UI_BuildBookMenu(pMenu);
        }
    }
    pMenu->TimingUpdate();
    Element* pTake = pMenu->Get58(g_idMenuBook_button_take);
    if (pTake && !g_pBookReference) pTake->SetVisible(false);
    if (!g_pWorldController->m_bFlagMenuMode) UI_RequestMenuModeOn(g_idMenuBook);
    pMenu->SetProperty(UI_PROPERTY_SCROLL_UP, (int)UI_BookPreviousPage, 0x20);
    pMenu->SetProperty(UI_PROPERTY_SCROLL_DOWN, (int)UI_BookNextPage, 0x20);
    Element* pPage = pMenu->Get58(g_idMenuBook_page_1);
    if (pPage) {
        g_iBookPageWidth = GetWidthOf(pPage);
        g_iBookPageHeight = GetHeightOf(pPage);
    }
    UI_LayOutBookText((int)pcText, 1);
    UI_SplitBookPages(0);
    ShowBookPage(pMenu, g_iBookPage, 0);
    ShowBookPage(pMenu, g_iBookPage + 1, 0);
    pMenu->PerformLayout(1);
    pMenu->SetProperty(UI_PROPERTY_BECOME_FRONT, (int)ReturnTrueHandler, 0x20);
    ScaleMenuToView(UI_PROPERTY_NULL);
    g_pDataHandler->AddSoundById("Book open", 0, 0,
        g_pWorldController->m_pAudioController->m_ucVolumeMaster * g_pWorldController->m_pAudioController->m_ucVolumeEffects / 250,
        1.0f, 0);
}

// Shows the picture for the state a button of the book or the journal is in.
bool UI_BookMenuButtonState(Element* pElement, unsigned short usEvent, int iA, int iB, Element* pSource) {   // 0x005ac5c0
    Element* pMenu = pSource->GetTopLevelParent();
    bool bHadRequest = pMenu->m_iUpdateReqTimestamp != 0;
    UI_ID idButton = pSource->m_id;
    UI_ID aidButtons[7] = {
        g_idMenuBook_button_take,
        g_idMenuBook_button_prev,
        g_idMenuBook_button_next,
        g_idMenuBook_button_close,
        g_idMenuJournal_button_bookmark_cancel,
        g_idMenuJournal_button_bookmark_topics,
        g_idMenuJournal_button_bookmark_quests,
    };
    UI_ID aaidPictures[3][7] = {
        {
            g_idMenuBook_button_take_idle,
            g_idMenuBook_button_prev_idle,
            g_idMenuBook_button_next_idle,
            g_idMenuBook_journal_idle,
            g_idMenuJournal_button_bookmark_cancel_idle,
            g_idMenuJournal_button_bookmark_topics_idle,
            g_idMenuJournal_button_bookmark_quests_idle,
        },
        {
            g_idMenuBook_button_take_over,
            g_idMenuBook_button_prev_over,
            g_idMenuBook_button_next_over,
            g_idMenuBook_journal_over,
            g_idMenuJournal_button_bookmark_cancel_over,
            g_idMenuJournal_button_bookmark_topics_over,
            g_idMenuJournal_button_bookmark_quests_over,
        },
        {
            g_idMenuBook_button_take_pressed,
            g_idMenuBook_button_prev_pressed,
            g_idMenuBook_button_next_pressed,
            g_idMenuBook_journal_pressed,
            g_idMenuJournal_button_bookmark_cancel_pressed,
            g_idMenuJournal_button_bookmark_topics_pressed,
            g_idMenuJournal_button_bookmark_quests_pressed,
        },
    };
    int iState;
    if (usEvent == 0x8032) {
        iState = 0;
    } else if (usEvent == 0x8033) {
        iState = 1;
    } else if (usEvent == 0x8034) {
        iState = 2;
    } else {
        return true;
    }
    int iButton = -1;
    for (int i = 0; i < 7; i++) {
        if (idButton == aidButtons[i]) {
            iButton = i;
            break;
        }
    }
    if (iButton != -1) {
        for (int j = 0; j < 3; j++) {
            bool bVisible = j == iState;
            Element* pPicture = pMenu->Get58(aaidPictures[j][iButton]);
            if (pPicture && pPicture->m_bVisibleAtLastUpdate != bVisible) {
                pMenu->TimingUpdate();
                pPicture->SetVisible(bVisible);
            }
        }
        if (!bHadRequest && pMenu->m_iUpdateReqTimestamp) pMenu->PerformLayout(1);
    }
    return true;
}
