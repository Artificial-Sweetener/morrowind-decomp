// Small Element accessors for the child offsets and the inherited limits.
#include <game/ui.h>

int Element::GetMaxWidth() {
    return (m_pParent && m_iMaxWidth == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetMaxWidth()
        : (m_iMaxWidth < 0 ? 0x3FFFFFFF : m_iMaxWidth);
}

int Element::GetMaxHeight() {
    return (m_pParent && m_iMaxHeight == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetMaxHeight()
        : (m_iMaxHeight < 0 ? 0x3FFFFFFF : m_iMaxHeight);
}

void Element::SetChildOffsetX(int iValue) {
    if (m_iChildOffsetX != iValue) {
        m_bFlagPosChanged = true;
        m_bFlagVisibilityChanged = true;
    }
    m_iChildOffsetX = iValue;
    if (iValue) m_bFlagAutoWidth = false;
}

void Element::SetChildOffsetY(int iValue) {
    if (m_iChildOffsetY != iValue) {
        m_bFlagPosChanged = true;
        m_bFlagVisibilityChanged = true;
    }
    m_iChildOffsetY = iValue;
    if (iValue) m_bFlagAutoHeight = false;
}

void Element::SetPositionX(int iValue) {
    if (m_iPositionX != iValue) m_bFlagPosChanged = true;
    m_iCachedOffsetX += iValue - m_iPositionX;
    m_iPositionX = iValue;
}

void Element::SetPositionY(int iValue) {
    if (m_iPositionY != iValue) m_bFlagPosChanged = true;
    m_iCachedOffsetY += iValue - m_iPositionY;
    m_iPositionY = iValue;
}

void Element::MoveTowardsFront(int iUnused) {
    Element* pParent = m_pParent;
    if (pParent) {
        for (unsigned int i = 1; i < pParent->m_vChildren.size(); ++i) {
            if (pParent->m_vChildren[i] == this) {
                Element* pPrevious = pParent->m_vChildren[i - 1];
                pParent->m_vChildren[i - 1] = this;
                pParent->m_vChildren[i] = pPrevious;
            }
        }
    }
}
