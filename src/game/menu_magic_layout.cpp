// The magic menu layout used when there is no saved layout to restore.
#include <game/menu_dialog.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern bool g_bUnknown7B2CB4;
extern bool g_bUnknown7B2CB5;
extern UI_ID g_idPartDragMenu_title_tint;
extern UI_ID g_idMenuMulti_title_button_1;
extern UI_ID g_idMenuMulti_title_button_2;
extern UI_ID g_idMagicMenu_icons_list;
extern UI_ID g_idMagicMenu_icons_list_inner;
extern UI_ID g_idMagicMenu_t_icon_row_1;
extern UI_ID g_idMagicMenu_t_icon_row_2;
extern UI_ID g_idMagicMenu_t_icon_row_3;
extern UI_ID g_idMagicMenu_spells_list;
extern UI_ID g_idUnknown7D4318;
extern UI_ID g_idUnknown7D4446;
extern UI_ID g_idMenuMagic_spell_names;
extern UI_ID g_idMenuMagic_spell_costs;
extern UI_ID g_idMenuMagic_spell_percents;
extern UI_ID g_idMenuMagic_item_names;
extern UI_ID g_idMenuMagic_item_costs;
extern UI_ID g_idMenuMagic_item_percents;

extern "C" void UI_CreatePartDragMenu(Element*);
extern "C" void UI_CreatePartHorizontalScrollPane();
bool UI_ToggleMenuFromTitleButton(Element* pSource);   // 0x005f62e0

static inline void SetFloatProperty(Element* pElement, Property eProperty, float fValue) {
    PropertyValue kValue;
    kValue.m_fFloat = fValue;
    pElement->SetProperty(eProperty, kValue, 2);
}

// Game settings used for the headings in the scroll pane.
enum MagicMenuHeading {
    kPowersHeading = 0x59D,
    kSpellsHeading = 0x598,
    kSpellValuesHeading = 0x1EF,
    kItemsHeading = 0x300,
    kItemValuesHeading = 0x1EE
};

static inline void AddLabel(Element* pRow, int iSetting) {
    Element* pLabel = pRow->CreateLabel(UI_PROPERTY_NULL,
        (const char*)g_pWorldController->GetGameSettingValue(iSetting), false, false);
    pLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
}

static inline void AddDivider(Element* pList) {
    Element* pDivider = pList->CreateImage(UI_PROPERTY_NULL, "Textures\\menu_divider.tga", false);
    pDivider->m_bFlagExtendImageToBounds = true;
    pDivider->m_fWidthProportional = 1.0f;
    UI_SetStandardProperty(pDivider, UI_PROPERTY_BORDER, 8, 1);
}

static inline void SetFlow(Element* pElement, int iDirection) {
    UI_SetStandardProperty(pElement, UI_PROPERTY_FLOW, iDirection, 0x10);
}

void UI_BuildMagicMenuLayout(Element* pMenu) {   // 0x005e0aa0
    g_bUnknown7B2CB4 = true;
    g_bUnknown7B2CB5 = true;
    Element* pParent = pMenu->m_pParent;
    pMenu->ReleaseContents(1);
    pMenu->Reinitialize();
    pMenu->ReattachToParent(pParent);
    pMenu->TimingUpdate();
    pMenu->CreateWidget(g_idMenuMagic, (int)UI_CreatePartDragMenu, 1);
    pMenu->SetText((const char*)g_pWorldController->GetGameSettingValue(GMST_sNone));
    UI_SetStandardProperty(pMenu, UI_PROPERTY_SAVABLE_MENU, UI_PROPERTY_TRUE, 0x10);
    UI_SetStandardProperty(pMenu, UI_PROPERTY_X_LOC, 240, 1);
    UI_SetStandardProperty(pMenu, UI_PROPERTY_Y_LOC, 160, 1);
    UI_SetStandardProperty(pMenu, UI_PROPERTY_WIDTH, 166, 1);
    UI_SetStandardProperty(pMenu, UI_PROPERTY_HEIGHT, 100, 1);
    UI_SetStandardProperty(pMenu, UI_PROPERTY_MIN_WIDTH, 186, 1);
    UI_SetStandardProperty(pMenu, UI_PROPERTY_MAX_WIDTH, 386, 1);
    UI_SetStandardProperty(pMenu, UI_PROPERTY_MIN_HEIGHT, 100, 1);
    SetFloatProperty(pMenu, UI_PROPERTY_MAX_HEIGHT, g_pWorldController->m_iViewHeight * 0.85f);

    Element* pTitle = pMenu->Get58(g_idPartDragMenu_title_tint);
    {
        Element* pButton = pTitle->CreateNif(g_idMenuMulti_title_button_1, "menu_rightbuttonup.NIF", false);
        pButton->SetWidth(18);
        pButton->m_fHeightProportional = 1.0f;
        pButton->SetProperty(UI_PROPERTY_CLICK, (int)UI_ToggleMenuFromTitleButton, 0x20);
        pButton->m_fAbsolutePositionAlignX = 1.0f;
        pButton->m_fAbsolutePositionAlignY = 0.5f;
    }
    Element* pDown = pTitle->CreateNif(g_idMenuMulti_title_button_2, "menu_rightbuttondown.NIF", false);
    pDown->SetWidth(18);
    pDown->m_fHeightProportional = 1.0f;
    pDown->SetProperty(UI_PROPERTY_CLICK, (int)UI_ToggleMenuFromTitleButton, 0x20);
    pDown->m_fAbsolutePositionAlignX = 1.0f;
    pDown->m_fAbsolutePositionAlignY = 0.5f;
    pDown->SetFlag57F2(0);

    // Fetch the drag menu root before passing the block arguments.
    Element* pRoot = UI_GetDragMenuMain(pMenu);
    Element* pMain = pRoot->CreateBlock(UI_PROPERTY_NULL, false);
    pMain->m_fWidthProportional = 1.0f;
    pMain->m_fHeightProportional = 1.0f;
    SetFlow(pMain, UI_PROPERTY_TOP_TO_BOTTOM);

    // The first icon row has a fixed height. The other two grow with their contents.
    Element* pIcons = pMain->CreateNif(g_idMagicMenu_icons_list, "menu_thin_border.NIF", false);
    pIcons->m_fWidthProportional = 1.0f;
    pIcons->SetAutoHeight(true);
    UI_SetStandardProperty(pIcons, UI_PROPERTY_BORDER, 4, 1);
    UI_SetStandardProperty(pIcons, UI_PROPERTY_PADDING, 4, 1);
    Element* pInner = pIcons->CreateBlock(g_idMagicMenu_icons_list_inner, false);
    pInner->SetAutoWidth(true);
    pInner->SetAutoHeight(true);
    UI_SetStandardProperty(pInner, UI_PROPERTY_MIN_WIDTH, 48, 1);
    SetFlow(pInner, UI_PROPERTY_TOP_TO_BOTTOM);
    Element* pFirst = pInner->CreateBlock(g_idMagicMenu_t_icon_row_1, false);
    pFirst->SetAutoWidth(true);
    pFirst->SetHeight(16);
    Element* pSecond = pInner->CreateBlock(g_idMagicMenu_t_icon_row_2, false);
    pSecond->SetAutoWidth(true);
    pSecond->SetAutoHeight(true);
    Element* pThird = pInner->CreateBlock(g_idMagicMenu_t_icon_row_3, false);
    pThird->SetAutoWidth(true);
    pThird->SetAutoHeight(true);

    Element* pBody = pMain->CreateBlock(UI_PROPERTY_NULL, false);
    pBody->m_fWidthProportional = 1.0f;
    pBody->m_fHeightProportional = 1.0f;
    Element* pScroll = pBody->CreateWidget(g_idMagicMenu_spells_list, (int)UI_CreatePartHorizontalScrollPane, 0);
    pScroll->m_fWidthProportional = 1.0f;
    pScroll->m_fHeightProportional = 1.0f;
    UI_SetStandardProperty(pScroll, UI_PROPERTY_BORDER, 4, 1);
    Element* pList = WidgetScrollPane_GetContentPane(pScroll);

    AddLabel(pList, kPowersHeading);
    Element* pPowers = pList->CreateBlock(UI_PROPERTY_NULL, false);
    SetFlow(pPowers, UI_PROPERTY_LEFT_TO_RIGHT);
    pPowers->m_fWidthProportional = 1.0f;
    pPowers->SetAutoHeight(true);
    {
        Element* pNames = pPowers->CreateBlock(g_idUnknown7D4318, false);
        pNames->m_fWidthProportional = 1.0f;
        pNames->SetAutoHeight(true);
        SetFlow(pNames, UI_PROPERTY_TOP_TO_BOTTOM);
    }
    {
        Element* pValues = pPowers->CreateBlock(g_idUnknown7D4446, false);
        pValues->SetAutoWidth(true);
        pValues->SetAutoHeight(true);
        pValues->m_iBorderLeft = 4;
        SetFloatProperty(pValues, UI_PROPERTY_ALIGN_X, 1.0f);
        SetFlow(pValues, UI_PROPERTY_TOP_TO_BOTTOM);
    }

    AddDivider(pList);
    Element* pSpellHeading = pList->CreateBlock(UI_PROPERTY_NULL, false);
    pSpellHeading->m_fWidthProportional = 1.0f;
    pSpellHeading->SetAutoHeight(true);
    UI_SetStandardProperty(pSpellHeading, UI_PROPERTY_BORDER_RIGHT, 5, 1);
    SetFloatProperty(pSpellHeading, UI_PROPERTY_ALIGN_X, -1.0f);
    AddLabel(pSpellHeading, kSpellsHeading);
    AddLabel(pSpellHeading, kSpellValuesHeading);
    Element* pSpells = pList->CreateBlock(UI_PROPERTY_NULL, false);
    SetFlow(pSpells, UI_PROPERTY_LEFT_TO_RIGHT);
    pSpells->m_fWidthProportional = 1.0f;
    pSpells->SetAutoHeight(true);
    {
        Element* pNames = pSpells->CreateBlock(g_idMenuMagic_spell_names, false);
        pNames->m_fWidthProportional = 1.0f;
        pNames->SetAutoHeight(true);
        SetFlow(pNames, UI_PROPERTY_TOP_TO_BOTTOM);
    }
    {
        Element* pValues = pSpells->CreateBlock(g_idMenuMagic_spell_costs, false);
        pValues->SetAutoWidth(true);
        pValues->SetAutoHeight(true);
        pValues->m_iBorderLeft = 4;
        SetFloatProperty(pValues, UI_PROPERTY_ALIGN_X, 1.0f);
        SetFlow(pValues, UI_PROPERTY_TOP_TO_BOTTOM);
    }
    {
        Element* pValues = pSpells->CreateBlock(g_idMenuMagic_spell_percents, false);
        pValues->SetAutoWidth(true);
        pValues->SetAutoHeight(true);
        pValues->m_iBorderRight = 4;
        SetFloatProperty(pValues, UI_PROPERTY_ALIGN_X, 0.0f);
        SetFlow(pValues, UI_PROPERTY_TOP_TO_BOTTOM);
    }

    AddDivider(pList);
    Element* pItemHeading = pList->CreateBlock(UI_PROPERTY_NULL, false);
    pItemHeading->m_fWidthProportional = 1.0f;
    pItemHeading->SetAutoHeight(true);
    UI_SetStandardProperty(pItemHeading, UI_PROPERTY_BORDER_RIGHT, 5, 1);
    SetFloatProperty(pItemHeading, UI_PROPERTY_ALIGN_X, -1.0f);
    AddLabel(pItemHeading, kItemsHeading);
    AddLabel(pItemHeading, kItemValuesHeading);
    Element* pItems = pList->CreateBlock(UI_PROPERTY_NULL, false);
    SetFlow(pItems, UI_PROPERTY_LEFT_TO_RIGHT);
    pItems->m_fWidthProportional = 1.0f;
    pItems->SetAutoHeight(true);
    {
        Element* pNames = pItems->CreateBlock(g_idMenuMagic_item_names, false);
        pNames->m_fWidthProportional = 1.0f;
        pNames->SetAutoHeight(true);
        SetFlow(pNames, UI_PROPERTY_TOP_TO_BOTTOM);
    }
    {
        Element* pValues = pItems->CreateBlock(g_idMenuMagic_item_costs, false);
        pValues->SetAutoWidth(true);
        pValues->SetAutoHeight(true);
        pValues->m_iBorderLeft = 4;
        SetFloatProperty(pValues, UI_PROPERTY_ALIGN_X, 1.0f);
        SetFlow(pValues, UI_PROPERTY_TOP_TO_BOTTOM);
    }
    {
        Element* pValues = pItems->CreateBlock(g_idMenuMagic_item_percents, false);
        pValues->SetAutoWidth(true);
        pValues->SetAutoHeight(true);
        pValues->m_iBorderRight = 4;
        SetFloatProperty(pValues, UI_PROPERTY_ALIGN_X, 0.0f);
        SetFlow(pValues, UI_PROPERTY_TOP_TO_BOTTOM);
    }

    g_bUnknown7B2CB4 = false;
    g_bUnknown7B2CB5 = false;
}
