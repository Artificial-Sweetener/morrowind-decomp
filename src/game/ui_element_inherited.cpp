// Element values that UI_PROPERTY_INHERIT passes up to the parent.
#include <stdlib.h>
#include <game/ui.h>

int Element::GetResolvedWidth() {
    return (m_pParent && m_iWidth == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetResolvedWidth()
        : abs(m_iWidth);
}

int Element::GetResolvedHeight() {
    return (m_pParent && m_iHeight == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetResolvedHeight()
        : abs(m_iHeight);
}

int Element::GetMinWidth() {
    return (m_pParent && m_iMinWidth == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetMinWidth()
        : m_iMinWidth;
}

int Element::GetMinHeight() {
    return (m_pParent && m_iMinHeight == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetMinHeight()
        : m_iMinHeight;
}

int Element::GetInheritedWidth() {
    return (m_pParent && m_iInheritedWidth == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetInheritedWidth()
        : m_iInheritedWidth;
}

int Element::GetInheritedHeight() {
    return (m_pParent && m_iInheritedHeight == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetInheritedHeight()
        : m_iInheritedHeight;
}
