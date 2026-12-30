// Build the spellmaking window, including its effect lists and price display.
#include <game/game_setting_ids.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuSpellmaking_Start;
extern UI_ID g_idMenuSpellmaking_helptag;
extern UI_ID g_idMenuSpellmaking_SpellName;
extern UI_ID g_idPartTextInput_length_limit;
extern UI_ID g_idMenuSpellmaking_SpellPointCost;
extern UI_ID g_idMenuSpellmaking_SpellChance;
extern UI_ID g_idMenuSpellmaking_Scroll;
extern UI_ID g_idMenuSpellmaking_Icon;
extern UI_ID g_idMenuSpellmaking_SpellCost;
extern UI_ID g_idMenuSpellmaking_Buybutton;
extern UI_ID g_idMenuSpellmaking_Cancelbutton;

void UI_CreatePartNonDragMenu();
extern "C" void UI_CreatePartTextInput(void*);
extern "C" void UI_CreatePartHorizontalScrollPane();
extern "C" void UI_CreatePartButton();
bool UI_ShowSpellmakingHelp(Element*, int, int, int, Element*);
void UI_FillSpellmakingEffects();
bool UI_BuyMadeSpell();
bool UI_CloseSpellmakingMenu(int);

enum {
    GMST_sSpellmakingMenuTitle = 0x2f5,
    GMST_sEnchantmentMenu4 = 0x291,
    GMST_sSpellmakingMenu1 = 0x2f6,
    GMST_sMagicEffects = 0x1ec,
    GMST_sEffects = 0x6c,
    GMST_sBarterDialog7 = 0x271,
    GMST_sEnchantmentMenu5 = 0x292
};

static inline PropertyValue ValueOf(int iValue) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    return kValue;
}

static inline PropertyValue ValueOf(float fValue) {
    PropertyValue kValue;
    kValue.m_fFloat = fValue;
    return kValue;
}

// Direct lookups preserve the register assignments across the label calls.
#define SettingText(iSetting) ((const char*)g_pWorldController->GetGameSettingValue(iSetting))

static inline void SetHelp(Element* pElement, int iTag) {
    pElement->SetProperty((Property)(unsigned short)g_idMenuSpellmaking_helptag, ValueOf(iTag), 1);
    pElement->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowSpellmakingHelp, 0x20);
}

void UI_BuildSpellmakingMenu(Element* pMenu) {
    pMenu->TimingUpdate();
    pMenu->CreateWidget(g_idMenuSpellmaking, (int)UI_CreatePartNonDragMenu, 1);
    pMenu->SetText(SettingText(GMST_sSpellmakingMenuTitle));
    pMenu->SetProperty(UI_PROPERTY_X_LOC, ValueOf(-200), 1);
    pMenu->SetProperty(UI_PROPERTY_Y_LOC, ValueOf(100), 1);
    pMenu->SetProperty(UI_PROPERTY_MIN_WIDTH, ValueOf(560), 1);
    pMenu->SetProperty(UI_PROPERTY_MIN_HEIGHT, ValueOf(400), 1);
    pMenu->SetProperty(UI_PROPERTY_REPEAT_KEYS, ValueOf(UI_PROPERTY_TRUE), 0x10);
    pMenu->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pMenu->SetProperty((Property)(unsigned short)g_idMenuSpellmaking_Start, ValueOf(1), 1);

    Element* pMain = UI_GetNonDragMenuMain(pMenu);
    Element* pHeader = pMain->CreateBlock(UI_PROPERTY_NULL, false);
    pHeader->m_fWidthProportional = 1.0f;
    pHeader->SetAutoHeight(true);
    pHeader->m_iBorderAllSides = 4;
    pHeader->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_LEFT_TO_RIGHT), 0x10);
    Element* pName = pHeader->CreateBlock(UI_PROPERTY_NULL, false);
    pName->SetWidth(270);
    pName->SetAutoHeight(true);
    pName->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    Element* pNameRow = pName->CreateBlock(UI_PROPERTY_NULL, false);
    pNameRow->m_fWidthProportional = 1.0f;
    pNameRow->SetAutoHeight(true);
    pNameRow->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    Element* pNameLabel = pNameRow->CreateLabel(UI_PROPERTY_NULL, SettingText(GMST_sName), false, false);
    SetHelp(pNameLabel, 1);
    pNameLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    Element* pBorder = pNameRow->CreateNif(UI_PROPERTY_NULL, "menu_thin_border.NIF", false);
    pBorder->SetProperty(UI_PROPERTY_WIDTH, ValueOf(210), 1);
    pBorder->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(30), 1);
    pBorder->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    pBorder->m_iBorderLeft = 5;
    pBorder->SetProperty(UI_PROPERTY_FOCUSABLE, ValueOf(UI_PROPERTY_TRUE), 0x10);
    Element* pInput = pBorder->CreateWidget(g_idMenuSpellmaking_SpellName, (int)UI_CreatePartTextInput, 0);
    pInput->SetText("|");
    pInput->m_iPaddingAllSides = 3;
    pInput->SetProperty((Property)(unsigned short)g_idPartTextInput_length_limit, ValueOf(31), 1);
    pInput->SetProperty(UI_PROPERTY_FOCUSABLE, ValueOf(UI_PROPERTY_FALSE), 0x10);

    Element* pTotals = pHeader->CreateBlock(UI_PROPERTY_NULL, false);
    pTotals->m_fWidthProportional = 1.0f;
    pTotals->SetAutoHeight(true);
    pTotals->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(1.0f), 2);
    pTotals->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    Element* pPoints = pTotals->CreateBlock(UI_PROPERTY_NULL, false);
    pPoints->m_fWidthProportional = 1.0f;
    pPoints->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(20), 1);
    pPoints->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(-1.0f), 2);
    Element* pPointLabel = pPoints->CreateLabel(UI_PROPERTY_NULL, SettingText(GMST_sEnchantmentMenu4), false, false);
    SetHelp(pPointLabel, 2);
    pPointLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pPoints->CreateLabel(g_idMenuSpellmaking_SpellPointCost, "0", false, false);
    Element* pChance = pTotals->CreateBlock(UI_PROPERTY_NULL, false);
    pChance->m_fWidthProportional = 1.0f;
    pChance->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(20), 1);
    pChance->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(-1.0f), 2);
    Element* pChanceLabel = pChance->CreateLabel(UI_PROPERTY_NULL, SettingText(GMST_sSpellmakingMenu1), false, false);
    SetHelp(pChanceLabel, 3);
    pChanceLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pChance->CreateLabel(g_idMenuSpellmaking_SpellChance, "0", false, false);

    Element* pEffects = pMain->CreateBlock(UI_PROPERTY_NULL, false);
    pEffects->m_fWidthProportional = 1.0f;
    pEffects->m_fHeightProportional = 1.0f;
    pEffects->m_iPaddingAllSides = 4;
    Element* pAvailable = pEffects->CreateBlock(UI_PROPERTY_NULL, false);
    pAvailable->SetProperty(UI_PROPERTY_WIDTH, ValueOf(200), 1);
    pAvailable->m_fHeightProportional = 1.0f;
    pAvailable->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    Element* pMagicLabel = pAvailable->CreateLabel(UI_PROPERTY_NULL, SettingText(GMST_sMagicEffects), false, false);
    pMagicLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    SetHelp(pMagicLabel, 5);
    Element* pList = pAvailable->CreateWidget(g_idMenuSpellmaking_EffectsScroll, (int)UI_CreatePartHorizontalScrollPane, 0);
    pList->m_fWidthProportional = 1.0f;
    pList->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(100), 1);
    UI_FillSpellmakingEffects();

    Element* pSelected = pEffects->CreateBlock(UI_PROPERTY_NULL, false);
    pSelected->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pSelected->m_fWidthProportional = 1.0f;
    pSelected->m_fHeightProportional = 1.0f;
    pSelected->SetProperty(UI_PROPERTY_BORDER_LEFT, ValueOf(10), 1);
    Element* pEffectsLabel = pSelected->CreateLabel(UI_PROPERTY_NULL, SettingText(GMST_sEffects), false, false);
    SetHelp(pEffectsLabel, 6);
    pEffectsLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    Element* pScroll = pSelected->CreateWidget(g_idMenuSpellmaking_Scroll, (int)UI_CreatePartHorizontalScrollPane, 0);
    pScroll->m_fWidthProportional = 1.0f;
    pScroll->m_fHeightProportional = 1.0f;
    Element* pContent = WidgetScrollPane_GetContentPane(pScroll);
    pContent->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pMenu->SetProperty((Property)(unsigned short)g_idMenuSpellmaking_Icon, (int)pContent, 8);

    Element* pFooter = pMain->CreateBlock(UI_PROPERTY_NULL, false);
    pFooter->m_fWidthProportional = 1.0f;
    pFooter->SetAutoHeight(true);
    pFooter->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    pFooter->m_iPaddingAllSides = 4;
    // The fixed-width spacer and the price row are siblings.
    Element* pSpacer = pFooter->CreateBlock(UI_PROPERTY_NULL, false);
    pSpacer->SetWidth(210);
    pSpacer->SetAutoHeight(true);
    pSpacer->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    Element* pPriceRow = pFooter->CreateBlock(UI_PROPERTY_NULL, false);
    pPriceRow->m_fWidthProportional = 1.0f;
    pPriceRow->SetAutoHeight(true);
    pPriceRow->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    Element* pPriceLabel = pPriceRow->CreateLabel(UI_PROPERTY_NULL, SettingText(GMST_sBarterDialog7), false, false);
    SetHelp(pPriceLabel, 4);
    pPriceLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pPriceLabel->m_iBorderRight = 10;
    Element* pCost = pPriceRow->CreateLabel(UI_PROPERTY_NULL, "0", false, false);
    pMenu->SetProperty((Property)(unsigned short)g_idMenuSpellmaking_SpellCost, (int)pCost, 8);
    pCost->SetText("0");
    pCost->SetProperty(UI_PROPERTY_RED, ValueOf(1.0f), 2);

    Element* pButtons = pFooter->CreateBlock(UI_PROPERTY_NULL, false);
    pButtons->m_fWidthProportional = 1.0f;
    pButtons->SetAutoHeight(true);
    pButtons->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(1.0f), 2);
    pButtons->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(1.0f), 2);
    Element* pBuy = pButtons->CreateWidget(g_idMenuSpellmaking_Buybutton, (int)UI_CreatePartButton, 0);
    pBuy->SetProperty(UI_PROPERTY_NAME, (int)"MenuSpellmaking_Buybutton", 8);
    pBuy->SetProperty(UI_PROPERTY_CLICK, (int)UI_BuyMadeSpell, 0x20);
    pBuy->SetText(SettingText(GMST_sEnchantmentMenu5));
    pBuy->m_iBorderAllSides = 0;
    pBuy->m_iBorderTop = 2;
    Element* pCancel = pButtons->CreateWidget(g_idMenuSpellmaking_Cancelbutton, (int)UI_CreatePartButton, 0);
    pCancel->SetProperty(UI_PROPERTY_NAME, (int)"MenuSpellmaking_Cancelbutton", 8);
    pCancel->SetProperty(UI_PROPERTY_CLICK, (int)UI_CloseSpellmakingMenu, 0x20);
    pCancel->SetText(SettingText(GMST_sCancel));
    pCancel->m_iBorderAllSides = 0;
    pCancel->m_iBorderTop = 2;
    pCancel->m_iBorderLeft = 4;
}
