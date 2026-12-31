// Resizes the scroll bars of the scroll panes under an element.
#include <game/ui.h>

extern UI_ID g_idPartScrollPane;    // 0x007d8134: the three kinds of pane
extern UI_ID g_idPartScrollPaneHor;    // 0x007d8214
extern UI_ID g_idPartScrollPaneVert;    // 0x007d8228
extern UI_ID g_idPartScrollPane_vert_scrollbar;    // 0x007d81cc
extern UI_ID g_idPartScrollPane_hor_scrollbar;     // 0x007d815c

bool __cdecl UI_UpdateVerticalScrollBar(Element* pElement, int iEvent, int iA, int iB, Element* pSource);     // 0x00649870: working name
bool __cdecl UI_UpdateHorizontalScrollBar(Element* pElement, int iEvent, int iA, int iB, Element* pSource);   // 0x00649a20: working name

// A macro rather than an inline function: the id is read again on every pass.
#define UPDATE_PANE_BARS(idPane) \
    for (pPane = pElement->FindChildAfterTag58(idPane, &pPane); pPane; \
         pPane = pElement->FindChildAfterTag58(idPane, &pPane)) { \
        bFound = true; \
        Element* pBar = pPane->FindChild(g_idPartScrollPane_vert_scrollbar); \
        if (pBar) { \
            UI_UpdateVerticalScrollBar(pBar, UI_PROPERTY_NULL, 0, 0, pBar); \
        } else { \
            pBar = pPane->FindChild(g_idPartScrollPane_hor_scrollbar); \
            if (pBar) UI_UpdateHorizontalScrollBar(pBar, UI_PROPERTY_NULL, 0, 0, pBar); \
        } \
    }

void UI_ScrollPane_UpdateScrollBars(Element* pElement) {   // 0x00649e40
    Element* pTop = pElement->GetTopLevelParent();
    Element* pPane = 0;
    bool bFound = false;
    bool bUpdatePending = pTop->m_iUpdateReqTimestamp != 0;
    pTop->TimingUpdate();
    UPDATE_PANE_BARS(g_idPartScrollPane);
    UPDATE_PANE_BARS(g_idPartScrollPaneHor);
    UPDATE_PANE_BARS(g_idPartScrollPaneVert);
    if (bFound) {
        if (!bUpdatePending) pTop->PerformLayout(true);
    } else if (!bUpdatePending) {
        pTop->m_iUpdateReqTimestamp = 0;
    }
}
