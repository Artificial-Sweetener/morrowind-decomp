// Placing the children of a UI element one after another, from left to right or
// from top to bottom, and sharing out the space that is left.
#include <math.h>
#include <stdlib.h>
#include <game/ui_element_layout.h>

// Expanded here; ui_element_inherited.cpp and ui_element_size.cpp have the
// copies that are called.
inline int Element::GetInheritedWidth() {
    return (m_pParent && m_iInheritedWidth == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetInheritedWidth() : m_iInheritedWidth;
}

inline int Element::GetInheritedHeight() {
    return (m_pParent && m_iInheritedHeight == (int)UI_PROPERTY_INHERIT) ? m_pParent->GetInheritedHeight() : m_iInheritedHeight;
}

inline void Element::SetWidth(int iWidth) {
    if (m_iWidth != iWidth) m_bFlagSizeChanged = true;
    if (iWidth < GetMinWidth()) iWidth = GetMinWidth();
    if (iWidth > GetMaxWidth()) iWidth = GetMaxWidth();
    m_iWidth = iWidth;
}

inline void Element::SetHeight(int iHeight) {
    if (m_iHeight != iHeight) m_bFlagSizeChanged = true;
    if (iHeight < GetMinHeight()) iHeight = GetMinHeight();
    if (iHeight > GetMaxHeight()) iHeight = GetMaxHeight();
    m_iHeight = iHeight;
}

// Each side's border or padding, or else the one for all sides. This function asks
// for a missing value first, unlike the helpers in ui_element_layout.h.
static inline int BorderLeft(const Element* p) { return p->m_iBorderLeft <= 0 ? p->m_iBorderAllSides : p->m_iBorderLeft; }
static inline int BorderRight(const Element* p) { return p->m_iBorderRight <= 0 ? p->m_iBorderAllSides : p->m_iBorderRight; }
static inline int BorderBottom(const Element* p) { return p->m_iBorderBottom <= 0 ? p->m_iBorderAllSides : p->m_iBorderBottom; }
static inline int BorderTop(const Element* p) { return p->m_iBorderTop <= 0 ? p->m_iBorderAllSides : p->m_iBorderTop; }

static inline int LeftPadding(const Element* p) { return p->m_iPaddingLeft <= 0 ? p->m_iPaddingAllSides : p->m_iPaddingLeft; }
static inline int RightPadding(const Element* p) { return p->m_iPaddingRight <= 0 ? p->m_iPaddingAllSides : p->m_iPaddingRight; }
static inline int BottomPadding(const Element* p) { return p->m_iPaddingBottom <= 0 ? p->m_iPaddingAllSides : p->m_iPaddingBottom; }
static inline int TopPadding(const Element* p) { return p->m_iPaddingTop <= 0 ? p->m_iPaddingAllSides : p->m_iPaddingTop; }

static inline int InnerWidth(Element* p) { return p->GetResolvedWidth() - LeftPadding(p) - RightPadding(p); }
static inline int InnerHeight(Element* p) { return p->GetResolvedHeight() - BottomPadding(p) - TopPadding(p); }
static inline int OuterHeight(Element* p) { return p->GetResolvedHeight() + BorderBottom(p) + BorderTop(p); }

static inline void SetOuterWidth(Element* p, int iOuter) { p->SetWidth(iOuter - BorderLeft(p) - BorderRight(p)); }
static inline void SetOuterHeight(Element* p, int iOuter) { p->SetHeight(iOuter - BorderBottom(p) - BorderTop(p)); }
static inline void SetOuterX(Element* p, int iX) { p->SetPositionX(iX + BorderLeft(p)); }
static inline void SetOuterY(Element* p, int iY) { p->SetPositionY(iY - BorderTop(p)); }

static inline bool IsVisible(const Element* p) { return p->m_bVisible; }
static inline bool IsAutoWidth(const Element* p) { return p->m_bFlagAutoWidth; }
static inline bool IsAutoHeight(const Element* p) { return p->m_bFlagAutoHeight; }
static inline float AlignX(const Element* p) { return p->m_fAbsolutePositionAlignX; }
static inline float AlignY(const Element* p) { return p->m_fAbsolutePositionAlignY; }

// A child with an alignment of its own on either axis stands apart from the others.
#define NOT_ALIGNED -1.0f

static inline bool IsPlacedInFlow(const Element* p) {
    return IsVisible(p) && AlignX(p) < 0.0f && AlignY(p) < 0.0f;
}

static inline float WidthShare(const Element* p) { return __max(0.0f, p->m_fWidthProportional); }
static inline float HeightShare(const Element* p) { return __max(0.0f, p->m_fHeightProportional); }

// The share of a child whose content needs more than its part is set aside as a
// number from here down, and put back when the children have their places.
// (A const float in place of these two macros compiles to different code.)
#define SHARE_SET_ASIDE -10.0f

// Sets a share aside, or puts it back.
static inline float ToggleShareSetAside(float fShare) { return -fShare - 10.0f; }

static inline UI_ID GetID(const PropertyValue& kValue) { return kValue.m_eProperty; }

const int NO_CHILD_OFFSET = 0x7FFFFFFF;

void Element::PlaceChildren() {   // 0x00584850
    float fAlign;
    Element** pp;
    float fShare;
    bool bAcross = GetID(GetProperty(UI_PROPERTY_FLOW, 0x10, 0, 0)) != UI_PROPERTY_TOP_TO_BOTTOM;
    int iSpace = bAcross ? InnerWidth(this) : InnerHeight(this);
    int iProportional = 0;
    int iUsedHeight = 0;
    int iUsedWidth = 0;
    int iOffsetX = m_iChildOffsetX == NO_CHILD_OFFSET ? 0 : m_iChildOffsetX;
    int iOffsetY = m_iChildOffsetY == NO_CHILD_OFFSET ? 0 : m_iChildOffsetY;
    int iSize = 0;
    if (!m_bVisible) return;
    if (GetID(GetProperty(UI_PROPERTY_DONT_CLOSE_CHILDREN, 0x10, 0, 0)) == UI_PROPERTY_TRUE) return;

    // Take what the other children need from the space, and count those that want a
    // share of the rest. The width and height limited to this element lead nowhere.
    pp = m_vChildren.begin();
    while (pp != m_vChildren.end()) {
        Element* pChild = *pp;
        if (IsPlacedInFlow(pChild)) {
            int iWidth = pChild->GetInheritedWidth();
            int iHeight = pChild->GetInheritedHeight();
            if (bAcross) {
                iWidth = __min(iWidth, GetInheritedWidth() - LeftPadding(this) - RightPadding(this) - iUsedWidth);
                iHeight = __min(iHeight, GetInheritedHeight() - BottomPadding(this) - TopPadding(this));
                iUsedWidth += iWidth + BorderLeft(pChild) + BorderRight(pChild);
            } else {
                iWidth = __min(iWidth, GetInheritedWidth() - LeftPadding(this) - RightPadding(this));
                iHeight = __min(iHeight, GetInheritedHeight() - BottomPadding(this) - TopPadding(this) - iUsedHeight);
                iUsedHeight += iHeight + BorderBottom(pChild) + BorderTop(pChild);
            }
            fShare = WidthShare(pChild);
            int iOuter = pChild->GetInheritedWidth() + BorderLeft(pChild) + BorderRight(pChild);
            bool bAuto = IsAutoWidth(pChild) == true;
            int iBorders = BorderLeft(pChild) + BorderRight(pChild);
            if (!bAcross) {
                fShare = HeightShare(pChild);
                iOuter = pChild->GetInheritedHeight() + BorderBottom(pChild) + BorderTop(pChild);
                bAuto = IsAutoHeight(pChild) == true;
                iBorders = BorderBottom(pChild) + BorderTop(pChild);
            }
            if (fShare > 0.0f) {
                iProportional++;
                iSpace -= iBorders;
            } else if (bAuto) {
                iOuter = __max(iOuter, 0);
                if (bAcross) SetOuterWidth(pChild, iOuter);
                else SetOuterHeight(pChild, iOuter);
                iSpace -= iOuter;
            } else if (bAcross ? AlignX(pChild) == NOT_ALIGNED : AlignY(pChild) == NOT_ALIGNED) {
                iSpace -= iOuter;
            } else {
                pp++;
                continue;
            }
        }
        pp++;
    }

    // A child whose content is larger than an even part of the space gets the size of
    // its content, and no share.
    if (iProportional && iSpace > 0) {
        pp = m_vChildren.begin();
        while (pp != m_vChildren.end()) {
            Element* pChild = *pp;
            if (!IsPlacedInFlow(pChild)) {
                pp++;
            } else if (bAcross) {
                fShare = WidthShare(pChild);
                if (iProportional && fShare > 0.0f) {
                    int iOuter = pChild->GetInheritedWidth() + BorderLeft(pChild) + BorderRight(pChild);
                    iSize = (int)floor(iSpace / iProportional);
                    if (iSize < iOuter) {
                        iProportional--;
                        iSpace += iSize - iOuter;
                        pChild->SetWidth(__max(iOuter, 0));
                        pChild->m_fWidthProportional = ToggleShareSetAside(fShare);
                    }
                }
                pp++;
            } else {
                fShare = HeightShare(pChild);
                if (iProportional && fShare > 0.0f) {
                    int iOuter = pChild->GetInheritedHeight() + BorderBottom(pChild) + BorderTop(pChild);
                    iSize = (int)floor(iSpace / iProportional);
                    if (iSize < iOuter) {
                        iProportional--;
                        iSpace += iSize - iOuter;
                        pChild->SetHeight(__max(iOuter, 0));
                        pChild->m_fHeightProportional = ToggleShareSetAside(fShare);
                    }
                }
                pp++;
            }
        }
    }

    // The size and place on the other axis. A negative limit on one size is a ratio to
    // the other.
    pp = m_vChildren.begin();
    while (pp != m_vChildren.end()) {
        Element* pChild = *pp;
        if (!IsPlacedInFlow(pChild)) {
            pp++;
        } else {
            // Changes nothing. Only the load of the child's id is left of this in the
            // game, so which id it was compared with is a guess.
            if (pChild->m_id == g_idMenuMulti) pChild = *pp;
            if (bAcross) {
                fShare = HeightShare(pChild);
                if (fShare > 0.0f) {
                    iSize = (int)floor((InnerHeight(this) - BorderBottom(pChild) - BorderTop(pChild)) * fShare);
                    iSize = __max(0, __min(iSize, pChild->GetMaxHeight()));
                    pChild->SetHeight(iSize);
                } else if (IsAutoHeight(pChild) == true) {
                    pChild->SetHeight(__max(0, pChild->GetInheritedHeight()));
                }
                if (pChild->m_iMaxWidth < 0) {
                    int iRatio = -pChild->m_iMaxWidth;
                    pChild->SetWidth((int)floor(1.0f / iSize * iRatio + 0.5f));
                }
                fAlign = __max(0.0f, GetProperty(UI_PROPERTY_ALIGN_Y, 2, 0, 0).m_fFloat);
                if (AlignY(pChild) == NOT_ALIGNED) {
                    SetOuterY(pChild, iOffsetY - TopPadding(this) - (int)(fAlign * (InnerHeight(this) - OuterHeight(pChild))));
                }
            } else {
                float fWidthShare = WidthShare(pChild);
                if (fWidthShare > 0.0f) {
                    iSize = (int)floor((GetResolvedWidth() - LeftPadding(this) - RightPadding(this)
                        - BorderLeft(pChild) - BorderRight(pChild)) * fWidthShare);
                    iSize = __max(0, __min(iSize, pChild->GetMaxWidth()));
                    pChild->SetWidth(iSize);
                } else if (IsAutoWidth(pChild) == true) {
                    pChild->SetWidth(__max(0, pChild->GetInheritedWidth()));
                }
                if (pChild->m_iMaxHeight < 0) {
                    int iRatio = -pChild->m_iMaxHeight;
                    pChild->SetHeight((int)floor(1.0f / iSize * iRatio + 0.5f));
                }
                fAlign = __max(0.0f, GetProperty(UI_PROPERTY_ALIGN_X, 2, 0, 0).m_fFloat);
                if (AlignX(pChild) == NOT_ALIGNED) {
                    SetOuterX(pChild, iOffsetX + LeftPadding(this)
                        + (int)(fAlign * (GetResolvedWidth() - LeftPadding(this) - RightPadding(this)
                            - (pChild->GetResolvedWidth() + BorderLeft(pChild) + BorderRight(pChild)))));
                }
            }
            pp++;
        }
    }

    if (iProportional > 0) {
        // The shares fill all of the space. iSize is the place of the next child here.
        iSize = bAcross ? LeftPadding(this) : -TopPadding(this);
        for (pp = m_vChildren.begin(); pp != m_vChildren.end(); pp++) {
            Element* pChild = *pp;
            if (IsVisible(pChild)) {
                if (bAcross) {
                    if (AlignX(pChild) == NOT_ALIGNED) {
                        fShare = WidthShare(pChild);
                        if (fShare > 0.0f) {
                            double dSize = iSpace / iProportional * fShare;
                            pChild->SetWidth(__max(0, (int)floor(dSize)));
                        }
                        // Never the case: the share is not negative.
                        if (fShare <= SHARE_SET_ASIDE) pChild->m_fWidthProportional = ToggleShareSetAside(fShare);
                        pChild->SetPositionX(iOffsetX + iSize + BorderLeft(pChild));
                        iSize += pChild->GetResolvedWidth() + BorderLeft(pChild) + BorderRight(pChild);
                    }
                } else {
                    if (AlignY(pChild) == NOT_ALIGNED) {
                        fShare = HeightShare(pChild);
                        if (fShare > 0.0f) {
                            double dSize = iSpace / iProportional * fShare;
                            pChild->SetHeight(__max(0, (int)floor(dSize)));
                        }
                        if (fShare <= SHARE_SET_ASIDE) pChild->m_fHeightProportional = ToggleShareSetAside(fShare);
                        pChild->SetPositionY(iOffsetY + iSize - BorderTop(pChild));
                        iSize -= pChild->GetResolvedHeight() + BorderBottom(pChild) + BorderTop(pChild);
                    }
                }
                pChild->PlaceChildren();
            }
        }
    } else {
        // No shares: the alignment of this element says where the row of children goes.
        int iPosition;
        if (bAcross) {
            iSpace = GetResolvedWidth();
            int iContent = GetInheritedWidth();
            if (iContent == 0 || (iSpace == iContent && m_pParent
                    && GetID(m_pParent->GetProperty(UI_PROPERTY_CHILD_SAME_WIDTH, 0x10, 0, 0)) == UI_PROPERTY_TRUE)) {
                iSpace = 0;
                for (pp = m_vChildren.begin(); pp != m_vChildren.end(); pp++) {
                    Element* pChild = *pp;
                    if (IsVisible(pChild)) iSpace += pChild->GetResolvedWidth() + BorderLeft(pChild) + BorderRight(pChild);
                }
                iSpace = GetResolvedWidth() - LeftPadding(this) - RightPadding(this) - iSpace;
            } else {
                iSpace -= iContent;
            }
            fAlign = GetProperty(UI_PROPERTY_ALIGN_X, 2, 0, 0).m_fFloat;
            if (fAlign < 0.0001f) iPosition = LeftPadding(this);
            else iPosition = LeftPadding(this) + (int)floor(iSpace * fAlign);
        } else {
            iSpace = GetResolvedHeight();
            int iContent = GetInheritedHeight();
            if (iContent == 0 || (iSpace == iContent && m_pParent
                    && GetID(m_pParent->GetProperty(UI_PROPERTY_CHILD_SAME_HEIGHT, 0x10, 0, 0)) == UI_PROPERTY_TRUE)) {
                iSpace = 0;
                for (pp = m_vChildren.begin(); pp != m_vChildren.end(); pp++) {
                    Element* pChild = *pp;
                    if (IsVisible(pChild)) iSpace += pChild->GetResolvedHeight() + BorderBottom(pChild) + BorderTop(pChild);
                }
                iSpace = GetResolvedHeight() - BottomPadding(this) - TopPadding(this) - iSpace;
            } else {
                iSpace -= iContent;
            }
            fAlign = GetProperty(UI_PROPERTY_ALIGN_Y, 2, 0, 0).m_fFloat;
            if (fAlign < 0.0001f) iPosition = -TopPadding(this);
            else iPosition = -(TopPadding(this) + (int)floor(iSpace * fAlign));
        }

        // A negative alignment puts the last child at the far end.
        pp = m_vChildren.begin();
        while (pp != m_vChildren.end()) {
            Element* pChild = *pp;
            if (!IsVisible(pChild)) {
                pp++;
            } else {
                if (iSpace < 0) iSpace = 0;
                if (fAlign < 0.0f && pp + 1 == m_vChildren.end()) iPosition += (bAcross ? 1 : -1) * iSpace;
                if (bAcross) {
                    if (AlignX(pChild) == NOT_ALIGNED) {
                        pChild->SetPositionX(iOffsetX + iPosition + BorderLeft(pChild));
                        iPosition += pChild->GetResolvedWidth() + BorderLeft(pChild) + BorderRight(pChild);
                    }
                } else {
                    if (AlignY(pChild) == NOT_ALIGNED) {
                        pChild->SetPositionY(iOffsetY + iPosition - BorderTop(pChild));
                        iPosition -= pChild->GetResolvedHeight() + BorderBottom(pChild) + BorderTop(pChild);
                    }
                }
                if (pChild->m_fWidthProportional <= SHARE_SET_ASIDE) {
                    pChild->m_fWidthProportional = ToggleShareSetAside(pChild->m_fWidthProportional);
                }
                if (pChild->m_fHeightProportional <= SHARE_SET_ASIDE) {
                    pChild->m_fHeightProportional = ToggleShareSetAside(pChild->m_fHeightProportional);
                }
                pChild->PlaceChildren();
                pp++;
            }
        }
    }
}
