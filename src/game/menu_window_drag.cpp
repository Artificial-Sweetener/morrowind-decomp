// Dragging a window by its frame. Function names are working names.
#include <game/ui.h>

extern UI_ID g_idPartDragMenu_curr_x;               // 0x007d78f8
extern UI_ID g_idPartDragMenu_has_changed;          // 0x007d78fa
extern UI_ID g_idPartDragMenu_curr_y;               // 0x007d79c0
extern bool g_bUnknown7B2CB5;                       // 0x007b2cb5

bool __cdecl UI_DragWindow(Element* pSource, int iEvent, int iX, int iY) {   // 0x0063d300
    Element* pMenu = pSource->GetTopLevelParent();
    pMenu->TimingUpdate();
    bool bWas = g_bUnknown7B2CB5;
    g_bUnknown7B2CB5 = true;
    int iOldX = pMenu->m_iPositionX;
    int iOldY = pMenu->m_iPositionY;

    int iPositionX = pMenu->m_iPositionX;
    const PropertyKey kAnchorX = *(PropertyKey*)&g_idPartDragMenu_curr_x;
    int iAnchorX = pMenu->GetProperty(kAnchorX, 1, 0, 0).m_iInteger;
    int iNewX = iPositionX + iX - iAnchorX;
    if (pMenu->m_iPositionX != iNewX) pMenu->m_bFlagPosChanged = true;
    pMenu->m_iCachedOffsetX += iNewX - pMenu->m_iPositionX;
    pMenu->m_iPositionX = iNewX;

    int iPositionY = pMenu->m_iPositionY;
    const PropertyKey kAnchorY = *(PropertyKey*)&g_idPartDragMenu_curr_y;
    int iAnchorY = pMenu->GetProperty(kAnchorY, 1, 0, 0).m_iInteger;
    int iNewY = iPositionY + iY - iAnchorY;
    if (pMenu->m_iPositionY != iNewY) pMenu->m_bFlagPosChanged = true;
    pMenu->m_iCachedOffsetY += iNewY - pMenu->m_iPositionY;
    pMenu->m_iPositionY = iNewY;

    if (iOldX != pMenu->m_iPositionX || iOldY != pMenu->m_iPositionY) {
        pMenu->RequestRelayout();
        PropertyValue kChanged;
        kChanged.m_iInteger = UI_PROPERTY_TRUE;
        pMenu->SetProperty((Property)(unsigned short)g_idPartDragMenu_has_changed, kChanged, 0x10);
    }
    g_bUnknown7B2CB5 = bWas;
    pMenu->SetProperty((Property)(unsigned short)g_idPartDragMenu_curr_x, iX, 1);
    pMenu->SetProperty((Property)(unsigned short)g_idPartDragMenu_curr_y, iY, 1);
    pMenu->m_bUnknown083 = true;
    pMenu->PerformLayout(1);
    pMenu->m_bUnknown083 = false;
    return true;
}
