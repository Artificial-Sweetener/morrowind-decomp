// Setting the size of a UI element within its limits.
#include <game/ui_element_layout.h>
#include <game/world_controller.h>

void Element::SetWidth(int iWidth) {   // 0x00581130
    if (m_iWidth != iWidth) m_bFlagSizeChanged = true;
    if (iWidth < GetMinWidth()) iWidth = GetMinWidth();
    if (iWidth > GetMaxWidth()) iWidth = GetMaxWidth();
    m_iWidth = iWidth;
}

void Element::SetHeight(int iHeight) {   // 0x00581210
    if (m_iHeight != iHeight) m_bFlagSizeChanged = true;
    if (iHeight < GetMinHeight()) iHeight = GetMinHeight();
    if (iHeight > GetMaxHeight()) iHeight = GetMaxHeight();
    m_iHeight = iHeight;
}

// Pixels a menu stays away from the edges of the screen, both sides together.
const int SCREEN_MARGIN = 4;

// Fits a menu into the view: first its size, then its position.
void Element::RequestRelayout() {   // 0x00583060
    int iViewWidth = g_pWorldController->m_iViewWidth - SCREEN_MARGIN;
    int iViewHeight = g_pWorldController->m_iViewHeight - SCREEN_MARGIN;
    int iHalfWidth = iViewWidth / 2;
    int iHalfHeight = iViewHeight / 2;
    int iLeft = m_iPositionX;
    int iRight = iLeft + GetResolvedWidth();
    int iTop = m_iPositionY;
    int iBottom = iTop - GetResolvedHeight();
    if (GetResolvedWidth() > iViewWidth) SetWidth(iViewWidth);
    if (GetResolvedHeight() > iViewHeight) SetHeight(iViewHeight);
    if (iLeft < -iHalfWidth) SetPositionX(-iHalfWidth);
    if (iRight > iHalfWidth) SetPositionX(iHalfWidth - GetResolvedWidth());
    if (iTop > iHalfHeight) SetPositionY(iHalfHeight);
    if (iBottom < -iHalfHeight) SetPositionY(GetResolvedHeight() - iHalfHeight);
}
