// Fitting the effect lists of the enchanting and spellmaking menus to the menu
// after it is resized. Function names are working names.
#include <limits.h>
#include <stdlib.h>
#include <game/debug.h>
#include <game/ui.h>

extern UI_ID g_idMenuEnchantment_EffectsScroll;     // 0x007d35ac
extern UI_ID g_idMenuEnchantment_scroll;            // 0x007d358e
extern UI_ID g_idMenuEnchantment_last_menu_width;   // 0x007d367a
extern UI_ID g_idMenuEnchantment_last_menu_height;  // 0x007d3570
extern UI_ID g_idMenuEnchantment_list_text_layout;  // 0x007d35a4
extern UI_ID g_idMenuSpellmaking_EffectsScroll;     // 0x007d6990
extern UI_ID g_idMenuSpellmaking_Scroll;            // 0x007d689c
extern UI_ID g_idMenuSpellmaking_last_menu_width;   // 0x007d690c
extern UI_ID g_idMenuSpellmaking_last_menu_height;  // 0x007d68d0
extern UI_ID g_idMenuSpellmaking_list_text_layout;  // 0x007d6918
extern UI_ID g_idPartScrollPane_outer_frame;        // 0x007d81c0
extern UI_ID g_idPartScrollPane_pane;               // 0x007d821c

void UI_ScrollPane_UpdateScrollBars(Element* pElement);   // 0x00649e40

static inline PropertyValue ValueOf(int iValue) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    return kValue;
}

static inline int GetWidthOf(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iWidth == UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedWidth();
    return abs(pElement->m_iWidth);
}

static inline int GetHeightOf(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iHeight == UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedHeight();
    return abs(pElement->m_iHeight);
}

static inline int GetPaddingLeftOf(Element* pElement) {
    return pElement->m_iPaddingLeft <= 0 ? pElement->m_iPaddingAllSides : pElement->m_iPaddingLeft;
}

static inline int GetPaddingRightOf(Element* pElement) {
    return pElement->m_iPaddingRight <= 0 ? pElement->m_iPaddingAllSides : pElement->m_iPaddingRight;
}

static inline void SetMaxWidthOf(Element* pElement, int iWidth) {
    if (pElement->m_iMaxWidth != iWidth) pElement->m_bFlagSizeChanged = true;
    pElement->m_iMaxWidth = iWidth;
}

bool UI_EnchantmentMenuUpdate(Element* pElement) {   // 0x005c2a30
    Element* pMenu = pElement->GetTopLevelParent();
    pMenu->SetProperty(UI_PROPERTY_UPDATE_DISABLE, ValueOf(UI_PROPERTY_TRUE), 0x10);
    Element* pEffects = pMenu->FindChild(g_idMenuEnchantment_EffectsScroll);
    Element* pList = pMenu->FindChild(g_idMenuEnchantment_scroll);
    Element* pEffectsFrame = pEffects->FindChild(g_idPartScrollPane_outer_frame);
    Element* pListFrame = pList->FindChild(g_idPartScrollPane_outer_frame);
    Element* pEffectsPane = pEffects->FindChild(g_idPartScrollPane_pane);
    Element* pListPane = pList->FindChild(g_idPartScrollPane_pane);
    PropertyKey kWidth;
    kWidth.m_id = g_idMenuEnchantment_last_menu_width;
    int iLastWidth = pMenu->GetProperty(kWidth, 1, 0, 0).m_iInteger;
    PropertyKey kHeight = *(PropertyKey*)&g_idMenuEnchantment_last_menu_height;
    int iLastHeight = pMenu->GetProperty(kHeight, 1, 0, 0).m_iInteger;
    int iWidth = GetWidthOf(pMenu);
    int iHeight = GetHeightOf(pMenu);
    if (iWidth != iLastWidth || iHeight != iLastHeight) {
        pMenu->TimingUpdate();
        pMenu->PerformLayout(1);
        pEffectsPane->SetAutoWidth(false);
        pEffectsPane->m_fWidthProportional = -1.0f;
        pEffectsPane->SetWidth(pEffectsFrame->GetResolvedWidth() - GetPaddingLeftOf(pEffectsFrame) - GetPaddingRightOf(pEffectsFrame));
        SetMaxWidthOf(pEffectsPane, pEffectsFrame->GetResolvedWidth() - GetPaddingLeftOf(pEffectsFrame) - GetPaddingRightOf(pEffectsFrame));
        pEffectsPane->SetProperty(UI_PROPERTY_WRAP_TEXT, ValueOf(UI_PROPERTY_TRUE), 0x10);
        pListPane->m_fWidthProportional = -1.0f;
        pListPane->SetAutoWidth(false);
        pListPane->SetWidth(GetWidthOf(pListFrame) - GetPaddingLeftOf(pListFrame) - GetPaddingRightOf(pListFrame));
        SetMaxWidthOf(pListPane, GetWidthOf(pListFrame) - GetPaddingLeftOf(pListFrame) - GetPaddingRightOf(pListFrame));
        std::vector<Element*>::iterator it = pListPane->m_vChildren.begin();
        std::vector<Element*>::iterator itEnd = pListPane->m_vChildren.end();
        while (it != itEnd) {
            Element* pLayout = (*it++)->FindChild(g_idMenuEnchantment_list_text_layout);
            if (pLayout) {
                pLayout->SetProperty(UI_PROPERTY_WRAP_TEXT, ValueOf(UI_PROPERTY_TRUE), 0x10);
                SetMaxWidthOf(pLayout, GetWidthOf(pLayout));
            }
        }
        pEffectsPane->SetContentChangedForType(true, UI_PROPERTY_TEXT);
        pListPane->SetContentChangedForType(true, UI_PROPERTY_TEXT);
        pMenu->PerformLayout(1);
        SetMaxWidthOf(pEffectsPane, INT_MAX);
        SetMaxWidthOf(pListPane, INT_MAX);
        it = pListPane->m_vChildren.begin();
        itEnd = pListPane->m_vChildren.end();
        while (it != itEnd) {
            Element* pLayout = (*it++)->FindChild(g_idMenuEnchantment_list_text_layout);
            if (pLayout) SetMaxWidthOf(pLayout, INT_MAX);
        }
    }
    UI_ScrollPane_UpdateScrollBars(pMenu);
    pMenu->SetProperty(UI_PROPERTY_UPDATE_DISABLE, ValueOf(UI_PROPERTY_FALSE), 0x10);
    return true;
}

bool UI_SpellmakingReflow(Element* pElement) {   // 0x00621520
    Element* pMenu = pElement->GetTopLevelParent();
    pMenu->SetProperty(UI_PROPERTY_UPDATE_DISABLE, ValueOf(UI_PROPERTY_TRUE), 0x10);
    Element* pEffects = pMenu->FindChild(g_idMenuSpellmaking_EffectsScroll);
    Element* pList = pMenu->FindChild(g_idMenuSpellmaking_Scroll);
    Element* pEffectsFrame = pEffects->FindChild(g_idPartScrollPane_outer_frame);
    Element* pListFrame = pList->FindChild(g_idPartScrollPane_outer_frame);
    Element* pEffectsPane = pEffects->FindChild(g_idPartScrollPane_pane);
    Element* pListPane = pList->FindChild(g_idPartScrollPane_pane);
    PropertyKey kWidth = *(PropertyKey*)&g_idMenuSpellmaking_last_menu_width;
    int iLastWidth = pMenu->GetProperty(kWidth, 1, 0, 0).m_iInteger;
    PropertyKey kHeight = *(PropertyKey*)&g_idMenuSpellmaking_last_menu_height;
    int iLastHeight = pMenu->GetProperty(kHeight, 1, 0, 0).m_iInteger;
    int iWidth = GetWidthOf(pMenu);
    int iHeight = GetHeightOf(pMenu);
    if (iWidth != iLastWidth || iHeight != iLastHeight) {
        DebugTrace(" @#$ Panel Width: %i", GetWidthOf(pListFrame));
        DebugTrace(" @#$ Pane  Width: %i", GetWidthOf(pListPane));
        pMenu->TimingUpdate();
        pMenu->PerformLayout(1);
        pEffectsPane->SetAutoWidth(false);
        pEffectsPane->m_fWidthProportional = -1.0f;
        pEffectsPane->SetWidth(pEffectsFrame->GetResolvedWidth() - GetPaddingLeftOf(pEffectsFrame) - GetPaddingRightOf(pEffectsFrame));
        SetMaxWidthOf(pEffectsPane, pEffectsFrame->GetResolvedWidth() - GetPaddingLeftOf(pEffectsFrame) - GetPaddingRightOf(pEffectsFrame));
        pEffectsPane->SetProperty(UI_PROPERTY_WRAP_TEXT, ValueOf(UI_PROPERTY_TRUE), 0x10);
        pListPane->m_fWidthProportional = -1.0f;
        pListPane->SetAutoWidth(false);
        pListPane->SetWidth(GetWidthOf(pListFrame) - GetPaddingLeftOf(pListFrame) - GetPaddingRightOf(pListFrame));
        SetMaxWidthOf(pListPane, GetWidthOf(pListFrame) - GetPaddingLeftOf(pListFrame) - GetPaddingRightOf(pListFrame));
        std::vector<Element*>::iterator it = pListPane->m_vChildren.begin();
        std::vector<Element*>::iterator itEnd = pListPane->m_vChildren.end();
        while (it != itEnd) {
            Element* pLayout = (*it++)->FindChild(g_idMenuSpellmaking_list_text_layout);
            if (pLayout) {
                pLayout->SetProperty(UI_PROPERTY_WRAP_TEXT, ValueOf(UI_PROPERTY_TRUE), 0x10);
                SetMaxWidthOf(pLayout, GetWidthOf(pLayout));
            }
        }
        pEffectsPane->SetContentChangedForType(true, UI_PROPERTY_TEXT);
        pListPane->SetContentChangedForType(true, UI_PROPERTY_TEXT);
        pMenu->PerformLayout(1);
        SetMaxWidthOf(pEffectsPane, INT_MAX);
        SetMaxWidthOf(pListPane, INT_MAX);
        it = pListPane->m_vChildren.begin();
        itEnd = pListPane->m_vChildren.end();
        while (it != itEnd) {
            Element* pLayout = (*it++)->FindChild(g_idMenuSpellmaking_list_text_layout);
            if (pLayout) SetMaxWidthOf(pLayout, INT_MAX);
        }
    }
    UI_ScrollPane_UpdateScrollBars(pMenu);
    pMenu->SetProperty(UI_PROPERTY_UPDATE_DISABLE, ValueOf(UI_PROPERTY_FALSE), 0x10);
    return true;
}
