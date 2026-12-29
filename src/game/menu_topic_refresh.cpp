// Keeping the topic menu up to date. Function names are working names.
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <game/dialogue.h>
#include <game/iterated_list.h>
#include <game/menu_dialog.h>
#include <game/ui.h>

extern UI_ID g_idMenuJournal;                       // 0x007d3dc0
extern UI_ID g_idMenuMulti;                         // 0x007d4ab0
extern UI_ID g_idMenuMulti_main;                    // 0x007d4b02
extern UI_ID g_idMenuTopic_bucket;                  // 0x007d7568
extern UI_ID g_idMenuTopic_last_width;              // 0x007d7640
extern UI_ID g_idMenuTopic_scroll_pane;             // 0x007d75d0
extern UI_ID g_idPartTextSelect_idle_color;         // 0x007d8384

bool UI_HyperTextActorEvent(Element*, int, int, int, Element*);   // 0x006361b0
void TES3_ui_updateTextSelectColorForState(Element* pElement, int iProperty, int iA, int iB, Element* pSource);   // 0x0064cb60

class ElementStringSink {
public:
    void SetTextValue(std::string strText);         // 0x00580d20
};

static inline int GetWidthOf(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iWidth == UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedWidth();
    return abs(pElement->m_iWidth);
}

static inline int GetHeightOf(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iHeight == UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedHeight();
    return abs(pElement->m_iHeight);
}

static inline int GetMaxWidthOf(Element* pElement) {
    return (pElement->m_pParent && pElement->m_iMaxWidth == UI_PROPERTY_INHERIT) ? pElement->m_pParent->GetMaxWidth()
        : (pElement->m_iMaxWidth >= 0 ? pElement->m_iMaxWidth : 0x3FFFFFFF);
}

static inline int GetMaxHeightOf(Element* pElement) {
    return (pElement->m_pParent && pElement->m_iMaxHeight == UI_PROPERTY_INHERIT) ? pElement->m_pParent->GetMaxHeight()
        : (pElement->m_iMaxHeight >= 0 ? pElement->m_iMaxHeight : 0x3FFFFFFF);
}

static inline void SetPositionXOf(Element* pElement, int iX) {
    if (pElement->m_iPositionX != iX) pElement->m_bFlagPosChanged = true;
    pElement->m_iCachedOffsetX += iX - pElement->m_iPositionX;
    pElement->m_iPositionX = iX;
}

static inline void SetPositionYOf(Element* pElement, int iY) {
    if (pElement->m_iPositionY != iY) pElement->m_bFlagPosChanged = true;
    pElement->m_iCachedOffsetY += iY - pElement->m_iPositionY;
    pElement->m_iPositionY = iY;
}

static inline PropertyValue ValueOf(int iProperty) {
    PropertyValue kValue;
    kValue.m_iInteger = iProperty;
    return kValue;
}

static inline PropertyValue ValueOf(void* pPointer) {
    PropertyValue kValue;
    kValue.m_pPointer = pPointer;
    return kValue;
}

static inline void* GetPointer(Element* pElement, UI_ID idProperty) {
    PropertyKey kKey;
    kKey.m_id = idProperty;
    return pElement->GetProperty(kKey, 8, 0, 0).m_pPointer;
}

static inline void SetPropertyValue(Element* pElement, UI_ID idProperty, int iProperty) {
    pElement->SetProperty((Property)idProperty, ValueOf(iProperty), UI_PROPERTY_TYPE_PROPERTY);
}

static inline void SetPointer(Element* pElement, UI_ID idProperty, void* pPointer) {
    pElement->SetProperty((Property)idProperty, ValueOf(pPointer), 8);
}

static inline void SetHandler(Element* pElement, Property eEvent, void* pHandler) {
    pElement->SetProperty(eEvent, ValueOf(pHandler), 0x20);
}

static inline void SetInteger(Element* pElement, UI_ID idProperty, int iValue) {
    pElement->SetProperty((Property)idProperty, ValueOf(iValue), 1);
}

// Element::SetText (0x0058ad30), which VC6 inlines here.
static inline void SetElementText(Element* pElement, const char* pcText) {
    ((ElementStringSink*)pElement)->SetTextValue(pcText);
}

// Whether the menu may lose the focus to pSource: not to a menu other than the
// journal and the dialogue menu.
bool UI_TopicMenuUnfocus(Element* pMenu, int iA, int iB, int iC, Element* pSource) {
    if (!pMenu) return false;
    if (pMenu->m_id != g_idMenuTopic) return true;
    bool bAllowed = pSource == UI_FindMenu(g_idMenuJournal) || pSource == UI_FindMenu(g_idMenuDialog) || pSource == pMenu;
    return bAllowed;
}

// Adds the topics that are not listed yet and colours the ones already heard.
void UI_RefreshTopicMenu() {
    Element* pMenu = UI_FindMenu(g_idMenuTopic);
    if (pMenu) {
        MobileObject* pActor = (MobileObject*)GetPointer(pMenu, g_idPartHyperText_actor);
        Element* pScroll = pMenu->Get58(g_idMenuTopic_scroll_pane);
        Element* pList = pScroll->Get58(g_idPartScrollPane_pane);
        Element* pBucket = pMenu->Get58(g_idMenuTopic_bucket);
        bool bHadRequest = pMenu->m_iUpdateReqTimestamp != 0;
        pMenu->TimingUpdate();
        IteratedList* pTopics = new IteratedList;
        CollectTopics(pActor, pTopics);
        std::vector<Element*>::iterator it;
        for (it = pList->m_vChildren.begin(); it != pList->m_vChildren.end(); it++) {
            SetPropertyValue(*it, g_idPartTextSelect_idle_color, UI_PROPERTY_NORMAL_COLOR);
        }
        it = pList->m_vChildren.begin();
        for (IteratedList::Node* pNode = pTopics->GetFirst(); pNode; pNode = pTopics->GetNext()) {
            Dialogue* pTopic = (Dialogue*)pNode->m_pData;
            if (it == pList->m_vChildren.end() || strcmp((*it)->GetText(), pTopic->GetTopicName())) {
                Element* pEntry = pBucket->CreateWidget(UI_PROPERTY_NULL, (int)UI_CreatePartTextSelect, 0);
                SetElementText(pEntry, pTopic->GetTopicName());
                SetPointer(pEntry, g_idPartHyperText_dialog, pTopic);
                SetHandler(pEntry, UI_PROPERTY_CLICK, (void*)UI_HyperTextActorEvent);
                if (pTopic->HasBeenHeard()) {
                    SetPropertyValue(pEntry, g_idPartTextSelect_idle_color, UI_PROPERTY_NORMAL_COLOR);
                } else {
                    SetPropertyValue(pEntry, g_idPartTextSelect_idle_color, UI_PROPERTY_ACTIVE_COLOR);
                }
                TES3_ui_updateTextSelectColorForState(pEntry, UI_PROPERTY_IDLE, 0, 0, pEntry);
                it = pEntry->MoveToParent(pList, it);
            }
            if (it != pList->m_vChildren.end()) it++;
        }
        if (!bHadRequest) {
            SetInteger(pList, g_idMenuTopic_last_width, -1);
            pMenu->PerformLayout(1);
        }
        delete pTopics;
    }
}

// Moves the menu to the corner of the area the open menus share and makes it a
// third as wide.
bool UI_PlaceTopicMenu(Element* pElement) {
    Element* pMenu = pElement->GetTopLevelParent();
    bool bHadRequest = pMenu->m_iUpdateReqTimestamp != 0;
    Element* pMulti = UI_FindMenu(g_idMenuMulti);
    if (pMulti) {
        Element* pMain = pMulti->Get58(g_idMenuMulti_main);
        pMenu->TimingUpdate();
        int iWidth = (int)floor(GetWidthOf(pMain) * 0.3333f) < GetMaxWidthOf(pMenu) ? (int)floor(GetWidthOf(pMain) * 0.3333f) : GetMaxWidthOf(pMenu);
        int iHeight = GetHeightOf(pMain) < GetMaxHeightOf(pMenu) ? GetHeightOf(pMain) : GetMaxHeightOf(pMenu);
        int iX = pMain->m_iAbsoluteX;
        int iY = pMain->m_iAbsoluteY;
        pMenu->SetWidth(iWidth);
        pMenu->SetHeight(iHeight);
        SetPositionXOf(pMenu, iX);
        SetPositionYOf(pMenu, iY);
        pMenu->SetVisible(true);
        if (!bHadRequest) pMenu->PerformLayout(1);
    }
    return true;
}
