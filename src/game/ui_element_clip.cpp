// The clipping rectangle of a UI element, and whether the mouse is in it.
#include <limits.h>
#include <game/ui_element_layout.h>

static inline void Clamp(int& iValue, int iMin, int iMax) {
    if (iValue < iMin) iValue = iMin;
    if (iValue > iMax) iValue = iMax;
}

// The part of the element that can be seen, inside its parent's own; the
// children are clipped to what the padding leaves of it. The branch for an
// element without a parent never runs: the function has returned by then.
//
// NOT MATCHING YET (0x00586c80): the size is right (858 bytes) but the registers
// of the four limits and the four edges are not. Tried: the order of the
// declarations and of the clamps, the parent read again or kept, limits by
// reference or copied, and Clamp by value, by reference and with the test
// turned round.
void Element::UpdateClipRect() {   // 0x00586c80
    if (!m_bVisible || !m_pParent) return;
    Element* pParent = m_pParent;
    int iLeft = m_iAbsoluteX;
    int iTop = m_iAbsoluteY;
    int iClipMinX = pParent->m_iClipMinX;
    int iClipMaxX = pParent->m_iClipMaxX;
    int iClipMinY = pParent->m_iClipMinY;
    int iClipMaxY = pParent->m_iClipMaxY;
    int iMinX, iMaxX, iMinY, iMaxY;
    if (!pParent) {
        iMinX = m_iPositionX;
        iMaxX = m_iPositionX + GetResolvedWidth();
        iMinY = m_iPositionY - GetResolvedHeight();
        iMaxY = m_iPositionY;
    } else {
        iMinX = iLeft;
        iMaxX = iLeft + GetResolvedWidth();
        iMinY = iTop - GetResolvedHeight();
        iMaxY = iTop;
        Clamp(iMinX, iClipMinX, iClipMaxX);
        Clamp(iMinY, iClipMinY, iClipMaxY);
        Clamp(iMaxX, iClipMinX, iClipMaxX);
        Clamp(iMaxY, iClipMinY, iClipMaxY);
        const ElementNodeBox& kBox = GetNodeBox(this);
        if (iLeft != iMinX || kBox.m_iMaxX - kBox.m_iMinX + iLeft != iMaxX
            || kBox.m_iMinY - kBox.m_iMaxY + iTop != iMinY || iTop != iMaxY) m_bFlagVisibilityChanged = true;
        iMinX = iLeft + PaddingLeft(this);
        iMaxX = iLeft + GetResolvedWidth() - PaddingRight(this);
        iMinY = iTop - GetResolvedHeight() + PaddingBottom(this);
        iMaxY = iTop - PaddingTop(this);
    }
    Clamp(iMinX, iClipMinX, iClipMaxX);
    Clamp(iMinY, iClipMinY, iClipMaxY);
    Clamp(iMaxX, iClipMinX, iClipMaxX);
    Clamp(iMaxY, iClipMinY, iClipMaxY);
    if (m_iClipMinX != iMinX) m_bFlagVisibilityChanged = true;
    m_iClipMinX = iMinX;
    if (m_iClipMaxX != iMaxX) m_bFlagVisibilityChanged = true;
    m_iClipMaxX = iMaxX;
    if (m_iClipMinY != iMinY) m_bFlagVisibilityChanged = true;
    m_iClipMinY = iMinY;
    if (m_iClipMaxY != iMaxY) m_bFlagVisibilityChanged = true;
    m_iClipMaxY = iMaxY;
    if (m_iClipMaxX - m_iClipMinX >= GetResolvedWidth() && m_iClipMaxY - m_iClipMinY >= GetResolvedHeight()) m_bFlagClippingChanged = false;
    else m_bFlagClippingChanged = true;
}

bool Element::CheckMouseEventInElement(int iX, int iY) {   // 0x00587730
    int iMouseX = iX;
    int iMouseY = iY;
    Element* pMenu = TopLevelParent(this);
    if (PropertyTypeOf(pMenu, UI_PROPERTY_CURSOR_SCALE)) {
        float fScale = pMenu->GetProperty(UI_PROPERTY_CURSOR_SCALE, 2, 0, 0).m_fFloat;
        if (fScale >= 0.0f) {
            iMouseX = (int)(iX * fScale);
            iMouseY = (int)(iY * fScale);
        }
    }
    if (!m_bVisible) return false;
    Element* pElement = this;
    if (m_pParent->m_iContentType == UI_PROPERTY_TEXT) pElement = m_pParent;
    int iLeft = pElement->m_iAbsoluteX;
    int iTop = pElement->m_iAbsoluteY;
    if (pElement->m_bHitTestNodeBox) {
        iLeft += GetNodeBox(pElement).m_iMinX;
        iTop -= GetNodeBox(pElement).m_iMinY;
    }
    int iRight = iLeft + pElement->GetResolvedWidth();
    int iBottom = iTop - pElement->GetResolvedHeight();
    if (iLeft == INT_MIN || iRight == INT_MAX || iBottom == INT_MIN || iTop == INT_MAX || iLeft == iRight || iTop == iBottom) return false;
    if (iMouseX < iLeft || iMouseX > iRight || iMouseY < iBottom || iMouseY > iTop) return false;
    Element* pParent = pElement->m_pParent;
    if (!pParent) return true;
    if (iMouseX < pParent->m_iClipMinX || iMouseX > pParent->m_iClipMaxX || iMouseY < pParent->m_iClipMinY || iMouseY > pParent->m_iClipMaxY) return false;
    return true;
}
