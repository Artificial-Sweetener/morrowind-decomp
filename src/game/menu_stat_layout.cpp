// The stats menu layout used when there is no saved layout to restore.
#include <game/mobile.h>
#include <game/ui.h>
#include <game/ui_element_layout.h>
#include <game/ui_parts.h>
#include <game/world_controller.h>

extern bool g_bUnknown7B2CB4;                                // 0x007b2cb4
extern bool g_bUnknown7B2CB5;                                // 0x007b2cb5
extern char g_szEmptyString[];                               // 0x007c6180
extern UI_ID g_idPartDragMenu_title_tint;                    // 0x007d7a14
extern UI_ID g_idPartDragMenu_main;                          // 0x007d7908
extern UI_ID g_idMenuMulti_title_button_1;                   // 0x007d49f6
extern UI_ID g_idMenuMulti_title_button_2;                   // 0x007d4a14
extern UI_ID g_idPartFillbar_show_text;                      // 0x007d7af4
extern UI_ID g_idPartFillbar_red;                            // 0x007d7b44
extern UI_ID g_idPartFillbar_green;                          // 0x007d7ad4
extern UI_ID g_idPartFillbar_blue;                           // 0x007d7a6c
extern UI_ID g_idMenuStat_message;                           // 0x007d6b82
extern UI_ID g_idMenuStat_left_main;                         // 0x007d6eca
extern UI_ID g_idMenuStat_mini_frame;                        // 0x007d6b74
extern UI_ID g_idMenuStat_scroll_pane;                       // 0x007d6d88
extern UI_ID g_idMenuStat_health_layout;                     // 0x007d6a4c
extern UI_ID g_idMenuStat_magica_layout;                     // 0x007d6ed2
extern UI_ID g_idMenuStat_fatigue_layout;                    // 0x007d6edc
extern UI_ID g_idMenuStat_level_layout;                      // 0x007d6b5a
extern UI_ID g_idMenuStat_level;                             // 0x007d6d30
extern UI_ID g_idMenuStat_race_layout;                       // 0x007d6bfc
extern UI_ID g_idMenuStat_race;                              // 0x007d6d90
extern UI_ID g_idMenuStat_class_layout;                      // 0x007d6ed4
extern UI_ID g_idMenuStat_class;                             // 0x007d6a4e
extern UI_ID g_idMenuStat_attribute_layout_strength;         // 0x007d6ec8
extern UI_ID g_idMenuStat_attribute_strength;                // 0x007d6d60
extern UI_ID g_idMenuStat_attribute_layout_intellegence;     // 0x007d6d38
extern UI_ID g_idMenuStat_attribute_intellegence;            // 0x007d6d46
extern UI_ID g_idMenuStat_attribute_layout_willpower;        // 0x007d6c22
extern UI_ID g_idMenuStat_attribute_willpower;               // 0x007d6d80
extern UI_ID g_idMenuStat_attribute_layout_agility;          // 0x007d6d58
extern UI_ID g_idMenuStat_attribute_agility;                 // 0x007d6b58
extern UI_ID g_idMenuStat_attribute_layout_speed;            // 0x007d6c18
extern UI_ID g_idMenuStat_attribute_speed;                   // 0x007d6db4
extern UI_ID g_idMenuStat_attribute_layout_endurance;        // 0x007d6b9e
extern UI_ID g_idMenuStat_attribute_endurance;               // 0x007d6daa
extern UI_ID g_idMenuStat_attribute_layout_personality;      // 0x007d6c08
extern UI_ID g_idMenuStat_attribute_personality;             // 0x007d6b94
extern UI_ID g_idMenuStat_attribute_layout_luck;             // 0x007d6da0
extern UI_ID g_idMenuStat_attribute_luck;                    // 0x007d6da8

enum {
    GMST_sClass = 0x17,
    GMST_sHealth = 0x39B,
    GMST_sRace = 0x39C,
    GMST_sLevel = 0x39D,
    GMST_sMagic = 0x3A8,
    GMST_sFatigue = 0x3AA
};

bool UI_ToggleMenuFromTitleButton(Element* pSource);                          // 0x005f62e0
bool UI_StatMessageClick(int iA, int iB, int iC, int iD, Element* pElement);   // 0x00627390
bool UI_ShowStatCharacterHelp(int iA, int iB, int iC, int iD, Element* pElement);   // 0x006273d0: level, race or class
bool UI_ShowStatAttributeHelp(int iA, int iB, int iC, int iD, Element* pElement);   // 0x00627a40

#define SETTING_TEXT(iSetting) ((const char*)g_pWorldController->GetGameSettingValue(iSetting))

static inline PropertyValue FloatValue(float fValue) {
    PropertyValue kValue;
    kValue.m_fFloat = fValue;
    return kValue;
}

static inline void SetBarColour(Element* pBar, int iColour) {
    PropertyValue kValue;
    kValue.m_fFloat = UI_GetColorRed(iColour);
    pBar->SetProperty((Property)(unsigned short)g_idPartFillbar_red, kValue, 2);
    pBar->SetProperty((Property)(unsigned short)g_idPartFillbar_green, FloatValue(UI_GetColorGreen(iColour)), 2);
    pBar->SetProperty((Property)(unsigned short)g_idPartFillbar_blue, FloatValue(UI_GetColorBlue(iColour)), 2);
}

static inline void SetFixedWidth(Element* pElement, int iWidth) {
    if (pElement->m_iMaxWidth != iWidth) pElement->m_bFlagSizeChanged = true;
    pElement->m_iMaxWidth = iWidth;
}

// In every row the empty block was meant as a gap of 15 between the two texts, but
// the width goes to the row itself.
void UI_BuildStatMenuLayout(Element* pMenu) {   // 0x00624dc0
    g_bUnknown7B2CB4 = true;
    g_bUnknown7B2CB5 = true;
    pMenu->TimingUpdate();
    pMenu->CreateWidget(g_idMenuStat, UI_CreatePartDragMenu, true);
    pMenu->SetText(g_pWorldController->GetMobilePlayer()->GetNPCInstance()->GetName());
    pMenu->SetPositionX(240);
    pMenu->SetPositionY(-160);
    pMenu->SetWidth(168);
    pMenu->SetHeight(120);
    SetFixedWidth(pMenu, 500);
    pMenu->SetProperty(UI_PROPERTY_SAVABLE_MENU, IntegerValue(UI_PROPERTY_TRUE), 0x10);

    Element* pTitle = pMenu->Get58(g_idPartDragMenu_title_tint);
    Element* pUp = pTitle->CreateNif(g_idMenuMulti_title_button_1, "menu_rightbuttonup.NIF", false);
    pUp->SetWidth(18);
    pUp->m_fHeightProportional = 1.0f;
    pUp->SetProperty(UI_PROPERTY_CLICK, (int)UI_ToggleMenuFromTitleButton, 0x20);
    pUp->m_fAbsolutePositionAlignX = 1.0f;
    pUp->m_fAbsolutePositionAlignY = 0.5f;
    Element* pDown = pTitle->CreateNif(g_idMenuMulti_title_button_2, "menu_rightbuttondown.NIF", false);
    pDown->SetWidth(18);
    pDown->m_fHeightProportional = 1.0f;
    pDown->SetProperty(UI_PROPERTY_CLICK, (int)UI_ToggleMenuFromTitleButton, 0x20);
    pDown->m_fAbsolutePositionAlignX = 1.0f;
    pDown->m_fAbsolutePositionAlignY = 0.5f;
    pDown->SetVisible(false);

    Element* pRoot = pMenu->Get58(g_idPartDragMenu_main);
    Element* pMain = pRoot->CreateBlock(UI_PROPERTY_NULL, false);
    pMain->m_fWidthProportional = 1.0f;
    pMain->m_fHeightProportional = 1.0f;
    pMain->SetProperty(UI_PROPERTY_FLOW, IntegerValue(UI_PROPERTY_LEFT_TO_RIGHT), 0x10);
    Element* pLeft = pMain->CreateBlock(g_idMenuStat_left_main, false);
    pLeft->SetProperty(UI_PROPERTY_FLOW, IntegerValue(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pLeft->SetAutoHeight(true);
    pLeft->SetAutoWidth(true);
    pLeft->SetProperty(UI_PROPERTY_MIN_WIDTH, IntegerValue(220), 1);

    Element* pVitals = pLeft->CreateNif(g_idMenuStat_mini_frame, "menu_thin_border.NIF", false);
    pVitals->SetProperty(UI_PROPERTY_FLOW, IntegerValue(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pVitals->SetProperty(UI_PROPERTY_BORDER, IntegerValue(4), 1);
    pVitals->SetProperty(UI_PROPERTY_PADDING, IntegerValue(4), 1);
    pVitals->m_fWidthProportional = 1.0f;
    pVitals->SetAutoWidth(true);
    pVitals->SetAutoHeight(true);

    Element* pHealthRow = pVitals->CreateBlock(g_idMenuStat_health_layout, false);
    pHealthRow->m_fWidthProportional = 1.0f;
    pHealthRow->SetAutoWidth(true);
    pHealthRow->SetAutoHeight(true);
    pHealthRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pHealthRow->SetProperty(UI_PROPERTY_ALIGN_Y, FloatValue(0.5f), 2);
    const char* pcHealth = SETTING_TEXT(GMST_sHealth);
    Element* pHealthLabel = pHealthRow->CreateLabel(UI_RegisterID("Health"), pcHealth, false, false);
    pHealthLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_StatMessageClick, 0x20);
    pHealthLabel->SetProperty((Property)(unsigned short)g_idMenuStat_message, IntegerValue(0), 1);
    pHealthLabel->SetProperty(UI_PROPERTY_BORDER_RIGHT, IntegerValue(5), 1);
    pHealthLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pHealthRow->CreateBlock(UI_PROPERTY_NULL, false);
    pHealthRow->SetWidth(15);
    pHealthRow->SetAutoHeight(true);
    Element* pHealthBar = pHealthRow->CreateWidget(g_idMenuStat_health_fillbar, UI_CreatePartFillbar, false);
    pHealthBar->SetProperty((Property)(unsigned short)g_idPartFillbar_show_text, IntegerValue(UI_PROPERTY_TRUE), 0x10);
    pHealthBar->SetProperty(UI_PROPERTY_WIDTH, IntegerValue(130), 1);
    pHealthBar->SetProperty(UI_PROPERTY_HEIGHT, IntegerValue(18), 1);
    pHealthBar->SetProperty((Property)(unsigned short)g_idMenuStat_message, IntegerValue(0), 1);
    SetBarColour(pHealthBar, UI_PROPERTY_HEALTH_COLOR);

    Element* pMagickaRow = pVitals->CreateBlock(g_idMenuStat_magica_layout, false);
    pMagickaRow->m_fWidthProportional = 1.0f;
    pMagickaRow->SetAutoWidth(true);
    pMagickaRow->SetAutoHeight(true);
    pMagickaRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pMagickaRow->SetProperty(UI_PROPERTY_ALIGN_Y, FloatValue(0.5f), 2);
    const char* pcMagicka = SETTING_TEXT(GMST_sMagic);
    Element* pMagickaLabel = pMagickaRow->CreateLabel(UI_RegisterID("Magica"), pcMagicka, false, false);
    pMagickaLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_StatMessageClick, 0x20);
    pMagickaLabel->SetProperty((Property)(unsigned short)g_idMenuStat_message, IntegerValue(1), 1);
    pMagickaLabel->SetProperty(UI_PROPERTY_BORDER_RIGHT, IntegerValue(5), 1);
    pMagickaLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pMagickaRow->CreateBlock(UI_PROPERTY_NULL, false);
    pMagickaRow->SetWidth(15);
    pMagickaRow->SetAutoHeight(true);
    Element* pMagickaBar = pMagickaRow->CreateWidget(g_idMenuStat_magic_fillbar, UI_CreatePartFillbar, false);
    pMagickaBar->SetProperty((Property)(unsigned short)g_idPartFillbar_show_text, IntegerValue(UI_PROPERTY_TRUE), 0x10);
    pMagickaBar->SetProperty(UI_PROPERTY_WIDTH, IntegerValue(130), 1);
    pMagickaBar->SetProperty(UI_PROPERTY_HEIGHT, IntegerValue(18), 1);
    pMagickaBar->SetProperty((Property)(unsigned short)g_idMenuStat_message, IntegerValue(1), 1);
    SetBarColour(pMagickaBar, UI_PROPERTY_MAGIC_COLOR);

    Element* pFatigueRow = pVitals->CreateBlock(g_idMenuStat_fatigue_layout, false);
    pFatigueRow->m_fWidthProportional = 1.0f;
    pFatigueRow->SetAutoWidth(true);
    pFatigueRow->SetAutoHeight(true);
    pFatigueRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pFatigueRow->SetProperty(UI_PROPERTY_ALIGN_Y, FloatValue(0.5f), 2);
    const char* pcFatigue = SETTING_TEXT(GMST_sFatigue);
    Element* pFatigueLabel = pFatigueRow->CreateLabel(UI_RegisterID("Fatigue"), pcFatigue, false, false);
    pFatigueLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_StatMessageClick, 0x20);
    pFatigueLabel->SetProperty((Property)(unsigned short)g_idMenuStat_message, IntegerValue(2), 1);
    pFatigueLabel->SetProperty(UI_PROPERTY_BORDER_RIGHT, IntegerValue(5), 1);
    pFatigueLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pFatigueRow->CreateBlock(UI_PROPERTY_NULL, false);
    pFatigueRow->SetWidth(15);
    pFatigueRow->SetAutoHeight(true);
    Element* pFatigueBar = pFatigueRow->CreateWidget(g_idMenuStat_fatigue_fillbar, UI_CreatePartFillbar, false);
    pFatigueBar->SetProperty((Property)(unsigned short)g_idPartFillbar_show_text, IntegerValue(UI_PROPERTY_TRUE), 0x10);
    pFatigueBar->SetProperty(UI_PROPERTY_WIDTH, IntegerValue(130), 1);
    pFatigueBar->SetProperty(UI_PROPERTY_HEIGHT, IntegerValue(18), 1);
    pFatigueBar->SetProperty((Property)(unsigned short)g_idMenuStat_message, IntegerValue(2), 1);
    SetBarColour(pFatigueBar, UI_PROPERTY_FATIGUE_COLOR);

    Element* pCharacter = pLeft->CreateNif(UI_PROPERTY_NULL, "menu_thin_border.NIF", false);
    pCharacter->SetProperty(UI_PROPERTY_FLOW, IntegerValue(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pCharacter->SetProperty(UI_PROPERTY_BORDER, IntegerValue(4), 1);
    pCharacter->SetProperty(UI_PROPERTY_PADDING, IntegerValue(4), 1);
    pCharacter->m_fWidthProportional = 1.0f;
    pCharacter->SetAutoWidth(true);
    pCharacter->SetAutoHeight(true);

    Element* pLevelRow = pCharacter->CreateBlock(g_idMenuStat_level_layout, false);
    pLevelRow->m_fWidthProportional = 1.0f;
    pLevelRow->SetAutoHeight(true);
    pLevelRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pLevelRow->SetProperty(UI_PROPERTY_ALIGN_Y, FloatValue(0.5f), 2);
    Element* pLevelLabel = pLevelRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sLevel), false, false);
    pLevelLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatCharacterHelp, 0x20);
    pLevelLabel->SetProperty((Property)(unsigned short)g_idMenuStat_message, IntegerValue(0), 1);
    pLevelLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pLevelRow->CreateBlock(UI_PROPERTY_NULL, false);
    pLevelRow->SetWidth(15);
    pLevelRow->SetAutoHeight(true);
    Element* pLevel = pLevelRow->CreateLabel(g_idMenuStat_level, g_szEmptyString, false, false);
    pLevel->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatCharacterHelp, 0x20);
    pLevel->SetProperty((Property)(unsigned short)g_idMenuStat_message, IntegerValue(0), 1);

    Element* pRaceRow = pCharacter->CreateBlock(g_idMenuStat_race_layout, false);
    pRaceRow->m_fWidthProportional = 1.0f;
    pRaceRow->SetAutoHeight(true);
    pRaceRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pRaceRow->SetProperty(UI_PROPERTY_ALIGN_Y, FloatValue(0.5f), 2);
    Element* pRaceLabel = pRaceRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sRace), false, false);
    pRaceLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatCharacterHelp, 0x20);
    pRaceLabel->SetProperty((Property)(unsigned short)g_idMenuStat_message, IntegerValue(1), 1);
    pRaceLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pRaceRow->CreateBlock(UI_PROPERTY_NULL, false);
    pRaceRow->SetWidth(15);
    pRaceRow->SetAutoHeight(true);
    Element* pRace = pRaceRow->CreateLabel(g_idMenuStat_race, g_szEmptyString, false, false);
    pRace->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatCharacterHelp, 0x20);
    pRace->SetProperty((Property)(unsigned short)g_idMenuStat_message, IntegerValue(1), 1);

    Element* pClassRow = pCharacter->CreateBlock(g_idMenuStat_class_layout, false);
    pClassRow->m_fWidthProportional = 1.0f;
    pClassRow->SetAutoHeight(true);
    pClassRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pClassRow->SetProperty(UI_PROPERTY_ALIGN_Y, FloatValue(0.5f), 2);
    Element* pClassLabel = pClassRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sClass), false, false);
    pClassLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatCharacterHelp, 0x20);
    pClassLabel->SetProperty((Property)(unsigned short)g_idMenuStat_message, IntegerValue(2), 1);
    pClassLabel->SetPaletteColour(UI_PROPERTY_HEADER_COLOR);
    pClassRow->CreateBlock(UI_PROPERTY_NULL, false);
    pClassRow->SetWidth(15);
    pClassRow->SetAutoHeight(true);
    Element* pClass = pClassRow->CreateLabel(g_idMenuStat_class, g_szEmptyString, false, false);
    pClass->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatCharacterHelp, 0x20);
    pClass->SetProperty((Property)(unsigned short)g_idMenuStat_message, IntegerValue(2), 1);

    Element* pAttributes = pLeft->CreateNif(UI_PROPERTY_NULL, "menu_thin_border.NIF", false);
    pAttributes->SetProperty(UI_PROPERTY_FLOW, IntegerValue(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pAttributes->SetProperty(UI_PROPERTY_BORDER, IntegerValue(4), 1);
    pAttributes->SetProperty(UI_PROPERTY_PADDING, IntegerValue(4), 1);
    pAttributes->m_fWidthProportional = 1.0f;
    pAttributes->SetAutoWidth(true);
    pAttributes->SetAutoHeight(true);

    Element* pStrengthRow = pAttributes->CreateBlock(g_idMenuStat_attribute_layout_strength, false);
    pStrengthRow->m_fWidthProportional = 1.0f;
    pStrengthRow->SetAutoHeight(true);
    pStrengthRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pStrengthRow->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    pStrengthRow->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(0), 1);
    Element* pStrengthLabel = pStrengthRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength), false, false);
    pStrengthLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    pStrengthLabel->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(0), 1);
    pStrengthRow->CreateBlock(UI_PROPERTY_NULL, false);
    pStrengthRow->SetWidth(15);
    pStrengthRow->SetAutoHeight(true);
    pStrengthRow->CreateLabel(g_idMenuStat_attribute_strength, g_szEmptyString, false, false);

    Element* pIntelligenceRow = pAttributes->CreateBlock(g_idMenuStat_attribute_layout_intellegence, false);
    pIntelligenceRow->m_fWidthProportional = 1.0f;
    pIntelligenceRow->SetAutoHeight(true);
    pIntelligenceRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pIntelligenceRow->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    Element* pIntelligenceLabel = pIntelligenceRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength + 1), false, false);
    pIntelligenceRow->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(1), 1);
    pIntelligenceLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    pIntelligenceLabel->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(1), 1);
    pIntelligenceRow->CreateBlock(UI_PROPERTY_NULL, false);
    pIntelligenceRow->SetWidth(15);
    pIntelligenceRow->SetAutoHeight(true);
    pIntelligenceRow->CreateLabel(g_idMenuStat_attribute_intellegence, g_szEmptyString, false, false);

    Element* pWillpowerRow = pAttributes->CreateBlock(g_idMenuStat_attribute_layout_willpower, false);
    pWillpowerRow->m_fWidthProportional = 1.0f;
    pWillpowerRow->SetAutoHeight(true);
    pWillpowerRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pWillpowerRow->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    Element* pWillpowerLabel = pWillpowerRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength + 2), false, false);
    pWillpowerRow->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(2), 1);
    pWillpowerLabel->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(2), 1);
    pWillpowerLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    pWillpowerRow->CreateBlock(UI_PROPERTY_NULL, false);
    pWillpowerRow->SetWidth(15);
    pWillpowerRow->SetAutoHeight(true);
    pWillpowerRow->CreateLabel(g_idMenuStat_attribute_willpower, g_szEmptyString, false, false);

    Element* pAgilityRow = pAttributes->CreateBlock(g_idMenuStat_attribute_layout_agility, false);
    pAgilityRow->m_fWidthProportional = 1.0f;
    pAgilityRow->SetAutoHeight(true);
    pAgilityRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pAgilityRow->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    Element* pAgilityLabel = pAgilityRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength + 3), false, false);
    pAgilityRow->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(3), 1);
    pAgilityLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    pAgilityLabel->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(3), 1);
    pAgilityRow->CreateBlock(UI_PROPERTY_NULL, false);
    pAgilityRow->SetWidth(15);
    pAgilityRow->SetAutoHeight(true);
    pAgilityRow->CreateLabel(g_idMenuStat_attribute_agility, g_szEmptyString, false, false);

    Element* pSpeedRow = pAttributes->CreateBlock(g_idMenuStat_attribute_layout_speed, false);
    pSpeedRow->m_fWidthProportional = 1.0f;
    pSpeedRow->SetAutoHeight(true);
    pSpeedRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pSpeedRow->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    Element* pSpeedLabel = pSpeedRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength + 4), false, false);
    pSpeedRow->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(4), 1);
    pSpeedLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    pSpeedLabel->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(4), 1);
    pSpeedRow->CreateBlock(UI_PROPERTY_NULL, false);
    pSpeedRow->SetWidth(15);
    pSpeedRow->SetAutoHeight(true);
    pSpeedRow->CreateLabel(g_idMenuStat_attribute_speed, g_szEmptyString, false, false);

    Element* pEnduranceRow = pAttributes->CreateBlock(g_idMenuStat_attribute_layout_endurance, false);
    pEnduranceRow->m_fWidthProportional = 1.0f;
    pEnduranceRow->SetAutoHeight(true);
    pEnduranceRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pEnduranceRow->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    Element* pEnduranceLabel = pEnduranceRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength + 5), false, false);
    pEnduranceRow->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(5), 1);
    pEnduranceLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    pEnduranceLabel->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(5), 1);
    pEnduranceRow->CreateBlock(UI_PROPERTY_NULL, false);
    pEnduranceRow->SetWidth(15);
    pEnduranceRow->SetAutoHeight(true);
    pEnduranceRow->CreateLabel(g_idMenuStat_attribute_endurance, g_szEmptyString, false, false);

    Element* pPersonalityRow = pAttributes->CreateBlock(g_idMenuStat_attribute_layout_personality, false);
    pPersonalityRow->m_fWidthProportional = 1.0f;
    pPersonalityRow->SetAutoHeight(true);
    pPersonalityRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pPersonalityRow->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    Element* pPersonalityLabel = pPersonalityRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength + 6), false, false);
    pPersonalityRow->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(6), 1);
    pPersonalityLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    pPersonalityLabel->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(6), 1);
    pPersonalityRow->CreateBlock(UI_PROPERTY_NULL, false);
    pPersonalityRow->SetWidth(15);
    pPersonalityRow->SetAutoHeight(true);
    pPersonalityRow->CreateLabel(g_idMenuStat_attribute_personality, g_szEmptyString, false, false);

    Element* pLuckRow = pAttributes->CreateBlock(g_idMenuStat_attribute_layout_luck, false);
    pLuckRow->m_fWidthProportional = 1.0f;
    pLuckRow->SetAutoHeight(true);
    pLuckRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pLuckRow->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    Element* pLuckLabel = pLuckRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength + 7), false, false);
    pLuckRow->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(7), 1);
    pLuckLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatAttributeHelp, 0x20);
    pLuckLabel->SetProperty((Property)(unsigned short)g_idMenuStat_attribute_strength, IntegerValue(7), 1);
    pLuckRow->CreateBlock(UI_PROPERTY_NULL, false);
    pLuckRow->SetWidth(15);
    pLuckRow->SetAutoHeight(true);
    pLuckRow->CreateLabel(g_idMenuStat_attribute_luck, g_szEmptyString, false, false);

    Element* pScroll = pMain->CreateWidget(g_idMenuStat_scroll_pane, UI_CreatePartHorizontalScrollPane, false);
    pScroll->SetProperty(UI_PROPERTY_BORDER, IntegerValue(4), 1);

    g_bUnknown7B2CB4 = false;
    g_bUnknown7B2CB5 = false;
}
