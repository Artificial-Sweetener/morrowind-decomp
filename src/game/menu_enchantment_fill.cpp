// Build the enchanting window, including the two effect panes and the service price.
#include <stdio.h>
#include <game/game_setting_ids.h>
#include <game/string_buffer.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuEnchantment_Start;
extern UI_ID g_idMenuEnchantment_helptag;
extern UI_ID g_idMenuEnchantment_SpellName;
extern UI_ID g_idPartTextInput_length_limit;
extern UI_ID g_idMenuEnchantment_Item;
extern UI_ID g_idMenuEnchantment_SoulGem;
extern UI_ID g_idMenuEnchantment_currentcharge;
extern UI_ID g_idMenuEnchantment_EnchantmentCharge;
extern UI_ID g_idMenuEnchantment_EnchantmentCost;
extern UI_ID g_idMenuEnchantment_soulcharge;
extern UI_ID g_idMenuEnchantment_scroll;
extern UI_ID g_idMenuEnchantment_Icon;
extern UI_ID g_idMenuEnchantment_casttype;
extern UI_ID g_idMenuEnchantment_Value;
extern UI_ID g_idMenuEnchantment_Cost;
extern UI_ID g_idMenuEnchantment_Buybutton;
extern UI_ID g_idMenuEnchantment_Cancelbutton;
extern bool g_bEnchantingService;
extern int g_aiItemCastTypeSettings[];   // 0x007947b8

void UI_CreatePartNonDragMenu();
extern "C" void UI_CreatePartTextInput(void*);
extern "C" void UI_CreatePartHorizontalScrollPane();
extern "C" void UI_CreatePartButton();
int GetGameLanguage();
bool UI_ShowEnchantCastTypeHelp(Element*, int, int, int, Element*);
bool UI_ClickEnchantItem(int, int, int, int);
bool UI_EnchantSoulGemClick(Element*, Property, int, int, Element*);
void UI_FillEnchantingEffects();
void UI_EnchantCastTypeClick(Element*, Property, int, int, Element*);
bool TES3_AttemptCreateEnchantedItem();
bool UI_CancelEnchantment(int);   // 0x005c32f0

enum {
    GMST_sItem = 0x2df,
    GMST_sSoulGem = 0x306,
    GMST_sEnchantmentMenu3 = 0x290,
    GMST_sCastCost = 0x307,
    GMST_sCharges = 0x28,
    GMST_sMagicEffects = 0x1ec,
    GMST_sEffects = 0x6c,
    GMST_sBarterDialog7 = 0x271,
    GMST_sEnchantmentMenu5 = 0x292,
    GMST_sCreate = 0x1e2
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

// Keep the lookup inline at each call site so VC6 preserves the layout register assignments.
#define SettingText(iSetting) ((const char*)g_pWorldController->GetGameSettingValue(iSetting))

static inline void SetHelp(Element* pElement, int iTag) {
    pElement->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowEnchantCastTypeHelp, 0x20);
    pElement->SetProperty((Property)(unsigned short)g_idMenuEnchantment_helptag, ValueOf(iTag), 1);
}

void UI_FillEnchantmentMenu(Element* pMenu) {
    pMenu->TimingUpdate();
    int iLanguage = GetGameLanguage();
    pMenu->CreateWidget(g_idMenuEnchantment, (int)UI_CreatePartNonDragMenu, 1);
    pMenu->SetProperty(UI_PROPERTY_X_LOC, ValueOf(-200), 1);
    pMenu->SetProperty(UI_PROPERTY_Y_LOC, ValueOf(100), 1);
    int iWidth = 660;
    if (iLanguage != 2) iWidth = 560;
    pMenu->SetProperty(UI_PROPERTY_MIN_WIDTH, ValueOf(iWidth), 1);
    pMenu->SetProperty(UI_PROPERTY_MIN_HEIGHT, ValueOf(450), 1);
    pMenu->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pMenu->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Start, ValueOf(1), 1);
    pMenu->SetProperty(UI_PROPERTY_REPEAT_KEYS, ValueOf(UI_PROPERTY_TRUE), 0x10);

    Element* pMain = UI_GetNonDragMenuMain(pMenu);
    Element* pHeader = pMain->CreateBlock(UI_PROPERTY_NULL, false);
    pHeader->m_fWidthProportional = 1.0f;
    pHeader->SetAutoHeight(true);
    pHeader->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_LEFT_TO_RIGHT), 0x10);
    pHeader->m_iPaddingAllSides = 4;

    Element* pName = pHeader->CreateBlock(UI_PROPERTY_NULL, false);
    if (iLanguage == 2) pName->SetWidth(430);
    else pName->SetWidth(300);
    pName->SetAutoHeight(true);
    pName->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.15f), 2);
    pName->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_LEFT_TO_RIGHT), 0x10);
    Element* pCaptions = pName->CreateBlock(UI_PROPERTY_NULL, false);
    if (iLanguage == 2) pCaptions->SetWidth(100);
    else pCaptions->SetWidth(55);
    pCaptions->SetAutoHeight(true);
    pCaptions->m_iPaddingAllSides = 4;
    pCaptions->m_iBorderRight = 5;
    pCaptions->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    Element* pNameLabel = pCaptions->CreateLabel(UI_PROPERTY_NULL, SettingText(GMST_sName), false, false);
    SetHelp(pNameLabel, 8);
    pNameLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pNameLabel->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.5f), 2);
    pNameLabel->SetProperty(UI_PROPERTY_BORDER_TOP, ValueOf(5), 1);

    Element* pItemCaption = pCaptions->CreateBlock(UI_PROPERTY_NULL, false);
    pItemCaption->m_fWidthProportional = 1.0f;
    pItemCaption->SetAutoHeight(true);
    pItemCaption->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(-1.0f), 2);
    Element* pItemLabel = pItemCaption->CreateLabel(UI_PROPERTY_NULL, SettingText(GMST_sItem), false, false);
    SetHelp(pItemLabel, 1);
    pItemLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pItemLabel->SetProperty(UI_PROPERTY_BORDER_TOP, ValueOf(30), 1);
    pItemLabel->SetProperty(UI_PROPERTY_BORDER_RIGHT, ValueOf(4), 1);

    Element* pFields = pName->CreateBlock(UI_PROPERTY_NULL, false);
    if (iLanguage == 2) pFields->SetWidth(330);
    else pFields->SetWidth(230);
    pFields->SetAutoHeight(true);
    pFields->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    Element* pBorder = pFields->CreateNif(UI_PROPERTY_NULL, "menu_thin_border.NIF", false);
    pBorder->SetProperty(UI_PROPERTY_WIDTH, ValueOf(230), 1);
    pBorder->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(30), 1);
    pBorder->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(1.0f), 2);
    pBorder->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    pBorder->SetProperty(UI_PROPERTY_BORDER_RIGHT, ValueOf(3), 1);
    pBorder->m_iPaddingAllSides = 4;
    pBorder->SetProperty(UI_PROPERTY_FOCUSABLE, ValueOf(UI_PROPERTY_TRUE), 0x10);
    Element* pInput = pBorder->CreateWidget(g_idMenuEnchantment_SpellName, (int)UI_CreatePartTextInput, 0);
    pInput->SetText("|");
    pInput->SetProperty(UI_PROPERTY_BORDER_LEFT, ValueOf(5), 1);
    pInput->SetProperty(UI_PROPERTY_BORDER_RIGHT, ValueOf(5), 1);
    pInput->SetProperty((Property)(unsigned short)g_idPartTextInput_length_limit, ValueOf(31), 1);
    pInput->SetProperty(UI_PROPERTY_FOCUSABLE, ValueOf(UI_PROPERTY_FALSE), 0x10);

    Element* pSlots = pFields->CreateBlock(UI_PROPERTY_NULL, false);
    if (iLanguage == 2) pSlots->SetWidth(460);
    else pSlots->SetWidth(260);
    pSlots->SetAutoHeight(true);
    pSlots->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    pSlots->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_LEFT_TO_RIGHT), 0x10);
    pSlots->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(-1.0f), 2);
    pSlots->m_iBorderTop = 8;
    Element* pItem = pSlots->CreateNif(g_idMenuEnchantment_Item, "menu_thin_border.NIF", false);
    pItem->SetProperty(UI_PROPERTY_WIDTH, ValueOf(60), 1);
    pItem->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(60), 1);
    pItem->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.6f), 2);
    pItem->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    pItem->m_iPaddingAllSides = 4;
    pItem->SetProperty(UI_PROPERTY_CLICK, (int)UI_ClickEnchantItem, 0x20);
    pItem->m_iBorderRight = 46;

    Element* pSoul = pSlots->CreateBlock(UI_PROPERTY_NULL, false);
    if (iLanguage == 2) pSoul->SetWidth(200);
    else pSoul->m_fWidthProportional = 1.0f;
    pSoul->SetAutoHeight(true);
    pSoul->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    Element* pSoulLabel = pSoul->CreateLabel(UI_PROPERTY_NULL, SettingText(GMST_sSoulGem), false, false);
    SetHelp(pSoulLabel, 2);
    pSoulLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pSoulLabel->m_iBorderRight = 8;
    Element* pGem = pSoul->CreateNif(g_idMenuEnchantment_SoulGem, "menu_thin_border.NIF", false);
    pGem->SetProperty(UI_PROPERTY_WIDTH, ValueOf(60), 1);
    pGem->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(60), 1);
    pGem->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.6f), 2);
    pGem->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    pGem->m_iPaddingAllSides = 4;
    pGem->SetProperty(UI_PROPERTY_CLICK, (int)UI_EnchantSoulGemClick, 0x20);

    // The three rows show enchantment capacity, cast cost and soul charge.
    Element* pTotals = pHeader->CreateBlock(UI_PROPERTY_NULL, false);
    pTotals->m_fWidthProportional = 1.0f;
    pTotals->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(100), 1);
    pTotals->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.5f), 2);
    pTotals->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(1.0f), 2);
    pTotals->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    char* pcText = g_kThreadSafeStringBuffer.Get();

    Element* pPoints = pTotals->CreateBlock(UI_PROPERTY_NULL, false);
    pPoints->m_fWidthProportional = 1.0f;
    pPoints->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(20), 1);
    pPoints->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(-1.0f), 2);
    sprintf(pcText, "%s: ", SettingText(GMST_sEnchantmentMenu3));
    Element* pPointsLabel = pPoints->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
    SetHelp(pPointsLabel, 3);
    pPointsLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pPointsLabel->m_iBorderLeft = 5;
    Element* pCharge = pPoints->CreateBlock(UI_PROPERTY_NULL, false);
    pCharge->SetAutoWidth(true);
    pCharge->SetHeight(20);
    pCharge->CreateLabel(g_idMenuEnchantment_currentcharge, "0", false, false);
    pCharge->CreateLabel(UI_PROPERTY_NULL, "\\", false, false);
    pCharge->CreateLabel(g_idMenuEnchantment_EnchantmentCharge, "0", false, false);

    Element* pCastCost = pTotals->CreateBlock(UI_PROPERTY_NULL, false);
    pCastCost->m_fWidthProportional = 1.0f;
    pCastCost->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(20), 1);
    pCastCost->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(-1.0f), 2);
    sprintf(pcText, " %s: ", SettingText(GMST_sCastCost));
    Element* pCostLabel = pCastCost->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
    SetHelp(pCostLabel, 4);
    pCostLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pCostLabel->SetText(pCostLabel->GetText());
    pCastCost->CreateLabel(g_idMenuEnchantment_EnchantmentCost, "1", false, false);

    Element* pSoulCharge = pTotals->CreateBlock(UI_PROPERTY_NULL, false);
    pSoulCharge->m_fWidthProportional = 1.0f;
    pSoulCharge->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(20), 1);
    pSoulCharge->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(-1.0f), 2);
    sprintf(pcText, " %s ", SettingText(GMST_sCharges));
    Element* pChargeLabel = pSoulCharge->CreateLabel(UI_PROPERTY_NULL, pcText, false, false);
    SetHelp(pChargeLabel, 5);
    pChargeLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pSoulCharge->CreateLabel(g_idMenuEnchantment_soulcharge, "0", false, false);

    // Populate the available effects before exposing the selected effects pane.
    Element* pEffects = pMain->CreateBlock(UI_PROPERTY_NULL, false);
    pEffects->m_fWidthProportional = 1.0f;
    pEffects->m_fHeightProportional = 1.0f;
    pEffects->m_iBorderTop = 5;
    pEffects->m_iBorderBottom = 6;
    Element* pAvailable = pEffects->CreateBlock(UI_PROPERTY_NULL, false);
    pAvailable->SetProperty(UI_PROPERTY_WIDTH, ValueOf(200), 1);
    pAvailable->m_fHeightProportional = 1.0f;
    pAvailable->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    Element* pMagicLabel = pAvailable->CreateLabel(UI_PROPERTY_NULL, SettingText(GMST_sMagicEffects), false, false);
    pMagicLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    SetHelp(pMagicLabel, 9);
    Element* pList = pAvailable->CreateWidget(g_idMenuEnchantment_EffectsScroll, (int)UI_CreatePartHorizontalScrollPane, 0);
    pList->m_fWidthProportional = 1.0f;
    pList->SetProperty(UI_PROPERTY_HEIGHT, ValueOf(100), 1);
    UI_FillEnchantingEffects();

    Element* pSelected = pEffects->CreateBlock(UI_PROPERTY_NULL, false);
    pSelected->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pSelected->m_fWidthProportional = 1.0f;
    pSelected->m_fHeightProportional = 1.0f;
    pSelected->SetProperty(UI_PROPERTY_BORDER_LEFT, ValueOf(10), 1);
    Element* pEffectsLabel = pSelected->CreateLabel(UI_PROPERTY_NULL, SettingText(GMST_sEffects), false, false);
    SetHelp(pEffectsLabel, 10);
    pEffectsLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    Element* pScroll = pSelected->CreateWidget(g_idMenuEnchantment_scroll, (int)UI_CreatePartHorizontalScrollPane, 0);
    pScroll->m_fWidthProportional = 1.0f;
    pScroll->m_fHeightProportional = 1.0f;
    Element* pContent = WidgetScrollPane_GetContentPane(pScroll);
    pContent->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pMenu->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Icon, (int)pContent, 8);

    // Only the enchanting service displays a price and a Buy button.
    Element* pFooter = pMain->CreateBlock(UI_PROPERTY_NULL, false);
    pFooter->m_fWidthProportional = 1.0f;
    pFooter->SetAutoHeight(true);
    pFooter->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    pFooter->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(1.0f), 2);
    Element* pCast = pFooter->CreateWidget(g_idMenuEnchantment_casttype, (int)UI_CreatePartButton, 0);
    SetHelp(pCast, 7);
    pCast->SetText(SettingText(g_aiItemCastTypeSettings[0]));
    pCast->SetProperty((Property)(unsigned short)g_idMenuEnchantment_Value, ValueOf(0), 1);
    pCast->m_iBorderAllSides = 0;
    pCast->SetProperty(UI_PROPERTY_CLICK, (int)UI_EnchantCastTypeClick, 0x20);
    pCast->m_iInheritedWidth = 0;
    if (pCast->m_iMinWidth != 199) pCast->m_bFlagSizeChanged = true;
    pCast->m_iMinWidth = 199;
    if (pCast->m_iMaxWidth != 199) pCast->m_bFlagSizeChanged = true;
    pCast->m_iMaxWidth = 199;
    pCast->m_iInheritedHeight = 1;

    Element* pPrice = pFooter->CreateBlock(UI_PROPERTY_NULL, false);
    pPrice->m_fWidthProportional = 1.0f;
    pPrice->SetAutoHeight(true);
    pPrice->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    Element* pPriceLabel = pPrice->CreateLabel(UI_PROPERTY_NULL, SettingText(GMST_sBarterDialog7), false, false);
    pPriceLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pPriceLabel->SetText(SettingText(GMST_sBarterDialog7));
    SetHelp(pPriceLabel, 6);
    pPriceLabel->SetProperty(UI_PROPERTY_BORDER_RIGHT, ValueOf(20), 1);
    pPriceLabel->m_iBorderLeft = 11;
    if (!g_bEnchantingService) pPriceLabel->SetVisible(false);

    Element* pAmount = pPrice->CreateBlock(UI_PROPERTY_NULL, false);
    pAmount->m_fWidthProportional = 1.0f;
    pAmount->SetAutoHeight(true);
    pAmount->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    Element* pCost = pAmount->CreateLabel(g_idMenuEnchantment_Cost, "1", false, false);
    pCost->SetText("1");
    if (!g_bEnchantingService) pCost->SetVisible(false);

    Element* pButtons = pFooter->CreateBlock(UI_PROPERTY_NULL, false);
    pButtons->m_fWidthProportional = 1.0f;
    pButtons->SetAutoHeight(true);
    pButtons->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(1.0f), 2);
    pButtons->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(1.0f), 2);
    pButtons->m_iBorderAllSides = 0;
    Element* pBuy = pButtons->CreateWidget(g_idMenuEnchantment_Buybutton, (int)UI_CreatePartButton, 0);
    pBuy->SetProperty(UI_PROPERTY_NAME, (int)"MenuEnchantment_Buybutton", 8);
    pBuy->SetProperty(UI_PROPERTY_CLICK, (int)TES3_AttemptCreateEnchantedItem, 0x20);
    pBuy->m_iBorderAllSides = 0;
    pBuy->m_iBorderRight = 2;
    if (g_bEnchantingService) pBuy->SetText(SettingText(GMST_sEnchantmentMenu5));
    else pBuy->SetText(SettingText(GMST_sCreate));

    Element* pCancel = pButtons->CreateWidget(g_idMenuEnchantment_Cancelbutton, (int)UI_CreatePartButton, 0);
    pCancel->SetProperty(UI_PROPERTY_NAME, (int)"MenuEnchantment_Cancelbutton", 8);
    pCancel->SetProperty(UI_PROPERTY_CLICK, (int)UI_CancelEnchantment, 0x20);
    pCancel->m_iBorderAllSides = 0;
    pCancel->SetText(SettingText(GMST_sCancel));
}
