// The stat review menu's layout: what the character generation shows before it ends.
#include <game/class.h>
#include <game/game_setting_ids.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/race.h>
#include <game/ui.h>
#include <game/ui_element_layout.h>
#include <game/ui_parts.h>
#include <game/world_controller.h>

extern char g_szEmptyString[];                               // 0x007c6180
extern UI_ID g_idPartFillbar_show_text;                      // 0x007d7af4
extern UI_ID g_idPartFillbar_red;                            // 0x007d7b44
extern UI_ID g_idPartFillbar_green;                          // 0x007d7ad4
extern UI_ID g_idPartFillbar_blue;                           // 0x007d7a6c
extern UI_ID g_idMenuStatReview_left_main;                   // 0x007d6fd8
extern UI_ID g_idMenuStatReview_race_layout;                 // 0x007d6f9c
extern UI_ID g_idMenuStatReview_message;                     // 0x007d705e
extern UI_ID g_idMenuStatReview_race;                        // 0x007d705c
extern UI_ID g_idMenuStatReview_class_layout;                // 0x007d70fc
extern UI_ID g_idMenuStatReview_class;                       // 0x007d6fd2
extern UI_ID g_idMenuStatReview_birth_layout;                // 0x007d7108
extern UI_ID g_idMenuStatReview_mini_frame;                  // 0x007d6f20
extern UI_ID g_idMenuStatReview_health_layout;               // 0x007d6fd0
extern UI_ID g_idMenuStatReview_health_fillbar;              // 0x007d6f32
extern UI_ID g_idMenuStatReview_magica_layout;               // 0x007d70dc
extern UI_ID g_idMenuStatReview_magic_fillbar;               // 0x007d7024
extern UI_ID g_idMenuStatReview_fatigue_layout;              // 0x007d7048
extern UI_ID g_idMenuStatReview_fatigue_fillbar;             // 0x007d6f0c
extern UI_ID g_idMenuStatReview_attribute_layout_strength;   // 0x007d7080
extern UI_ID g_idMenuStatReview_attribute_strength;          // 0x007d7082
extern UI_ID g_idMenuStatReview_attribute_layout_intellegence; // 0x007d6f14
extern UI_ID g_idMenuStatReview_attribute_intellegence;      // 0x007d6f52
extern UI_ID g_idMenuStatReview_attribute_layout_willpower;  // 0x007d70e4
extern UI_ID g_idMenuStatReview_attribute_willpower;         // 0x007d6f1c
extern UI_ID g_idMenuStatReview_attribute_layout_agility;    // 0x007d7070
extern UI_ID g_idMenuStatReview_attribute_agility;           // 0x007d6fe4
extern UI_ID g_idMenuStatReview_attribute_layout_speed;      // 0x007d7088
extern UI_ID g_idMenuStatReview_attribute_speed;             // 0x007d7072
extern UI_ID g_idMenuStatReview_attribute_layout_endurance;  // 0x007d6fbc
extern UI_ID g_idMenuStatReview_attribute_endurance;         // 0x007d6f00
extern UI_ID g_idMenuStatReview_attribute_layout_personality; // 0x007d7018
extern UI_ID g_idMenuStatReview_attribute_personality;       // 0x007d7114
extern UI_ID g_idMenuStatReview_attribute_layout_luck;       // 0x007d6fdc
extern UI_ID g_idMenuStatReview_attribute_luck;              // 0x007d6f30
extern UI_ID g_idMenuStatReview_scroll_pane;                 // 0x007d70e6
extern UI_ID g_idMenuStatReview_BackButton;                  // 0x007d70fe
extern UI_ID g_idMenuStatReview_Okbutton;                    // 0x007d7054

class NamedRecord {
public:
    const char* GetName();                                   // 0x00474d00: a birth sign's name
};

enum {
    GMST_sClass = 0x17,
    GMST_sHealth = 0x39B,
    GMST_sRace = 0x39C,
    GMST_sBirthSign = 0x3A0,
    GMST_sMagic = 0x3A8,
    GMST_sFatigue = 0x3AA
};

bool UI_StatReviewBackToName();                              // 0x0062f4a0
bool UI_StatReviewBackA();                                   // 0x0062f4e0: to the class
bool UI_StatReviewBackB();                                   // 0x0062f520: to the race
bool UI_StatReviewBackC();                                   // 0x0062f560: to the birth sign
bool UI_CloseServiceMenu();                                  // 0x0062eb40
bool UI_CloseStatReviewThenNext();                           // 0x0062ebf0
bool UI_StatReviewMessageClick(int iA, int iB, int iC, int iD, Element* pElement);        // 0x0062e260
bool UI_ShowStatReviewCharacterHelp(int iA, int iB, int iC, int iD, Element* pElement);   // 0x0062e2a0: race, class or birth sign
bool UI_StatReviewAttributeClick(int iA, int iB, int iC, int iD, Element* pElement);      // 0x0062eac0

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

static inline void SetFixedMinWidth(Element* pElement, int iWidth) {
    if (pElement->m_iMinWidth != iWidth) pElement->m_bFlagSizeChanged = true;
    pElement->m_iMinWidth = iWidth;
}

static inline void SetMaxHeight(Element* pElement, int iHeight) {
    if (pElement->m_iMaxHeight != iHeight) pElement->m_bFlagSizeChanged = true;
    pElement->m_iMaxHeight = iHeight;
}

void UI_BuildStatReviewMenuLayout(Element* pMenu) {   // 0x0062ba10
    pMenu->TimingUpdate();
    pMenu->CreateWidget(g_idMenuStatReview, UI_CreatePartNonDragMenu, true);
    SetFixedMinWidth(pMenu, 520);
    pMenu->SetHeight(360);
    pMenu->SetProperty(UI_PROPERTY_FLOW, IntegerValue(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);

    Element* pMain = pMenu->CreateBlock(UI_PROPERTY_NULL, false);
    pMain->m_fWidthProportional = 1.0f;
    pMain->SetHeight(360);
    pMain->SetProperty(UI_PROPERTY_FLOW, IntegerValue(UI_PROPERTY_LEFT_TO_RIGHT), 0x10);
    Element* pLeft = pMain->CreateBlock(g_idMenuStatReview_left_main, false);
    pLeft->SetProperty(UI_PROPERTY_FLOW, IntegerValue(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pLeft->SetAutoHeight(true);
    pLeft->SetAutoWidth(true);
    pLeft->SetProperty(UI_PROPERTY_MIN_WIDTH, IntegerValue(250), 1);
    pLeft->SetProperty(UI_PROPERTY_WIDTH, IntegerValue(250), 1);

    // Each button goes back to the menu in which that choice was made.
    Element* pCharacter = pLeft->CreateNif(UI_PROPERTY_NULL, "menu_thin_border.NIF", false);
    pCharacter->SetProperty(UI_PROPERTY_FLOW, IntegerValue(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pCharacter->SetProperty(UI_PROPERTY_BORDER, IntegerValue(4), 1);
    pCharacter->SetProperty(UI_PROPERTY_PADDING, IntegerValue(4), 1);
    pCharacter->m_fWidthProportional = 1.0f;
    pCharacter->SetAutoWidth(true);
    pCharacter->SetAutoHeight(true);

    Element* pNameRow = pCharacter->CreateBlock(UI_PROPERTY_NULL, false);
    pNameRow->m_fWidthProportional = 1.0f;
    pNameRow->SetAutoHeight(true);
    pNameRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pNameRow->SetProperty(UI_PROPERTY_ALIGN_Y, FloatValue(0.5f), 2);
    Element* pNameButton = pNameRow->CreateWidget(UI_PROPERTY_NULL, UI_CreatePartButton, false);
    pNameButton->SetText(SETTING_TEXT(GMST_sName));
    pNameButton->SetProperty(UI_PROPERTY_CLICK, (int)UI_StatReviewBackToName, 0x20);
    Actor* pPlayer = g_pWorldController->GetMobilePlayer()->GetNPCInstance();
    pNameRow->CreateLabel(UI_PROPERTY_NULL, pPlayer->GetName(), false, false);

    Element* pRaceRow = pCharacter->CreateBlock(g_idMenuStatReview_race_layout, false);
    pRaceRow->m_fWidthProportional = 1.0f;
    pRaceRow->SetAutoHeight(true);
    pRaceRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pRaceRow->SetProperty(UI_PROPERTY_ALIGN_Y, FloatValue(0.5f), 2);
    Element* pRaceButton = pRaceRow->CreateWidget(UI_PROPERTY_NULL, UI_CreatePartButton, false);
    pRaceButton->SetText(SETTING_TEXT(GMST_sRace));
    pRaceButton->SetProperty((Property)(unsigned short)g_idMenuStatReview_message, IntegerValue(1), 1);
    pRaceButton->SetProperty(UI_PROPERTY_CLICK, (int)UI_StatReviewBackB, 0x20);
    Race* pRaceRecord = ((NPCInstance*)g_pWorldController->GetMobilePlayer()->GetNPCInstance())->m_pNPC->GetRace();
    Element* pRace = pRaceRow->CreateLabel(g_idMenuStatReview_race, pRaceRecord->GetObjectID(), false, false);
    pRace->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatReviewCharacterHelp, 0x20);
    pRace->SetProperty((Property)(unsigned short)g_idMenuStatReview_message, IntegerValue(1), 1);

    Element* pClassRow = pCharacter->CreateBlock(g_idMenuStatReview_class_layout, false);
    pClassRow->m_fWidthProportional = 1.0f;
    pClassRow->SetAutoHeight(true);
    pClassRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pClassRow->SetProperty(UI_PROPERTY_ALIGN_Y, FloatValue(0.5f), 2);
    Element* pClassButton = pClassRow->CreateWidget(UI_PROPERTY_NULL, UI_CreatePartButton, false);
    pClassButton->SetText(SETTING_TEXT(GMST_sClass));
    pClassButton->SetProperty((Property)(unsigned short)g_idMenuStatReview_message, IntegerValue(2), 1);
    pClassButton->SetProperty(UI_PROPERTY_CLICK, (int)UI_StatReviewBackA, 0x20);
    Class* pClassRecord = g_pWorldController->GetMobilePlayer()->GetNPCInstance()->GetClass();
    Element* pClass = pClassRow->CreateLabel(g_idMenuStatReview_class, pClassRecord->GetObjectID(), false, false);
    pClass->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatReviewCharacterHelp, 0x20);
    pClass->SetProperty((Property)(unsigned short)g_idMenuStatReview_message, IntegerValue(2), 1);

    // The birth sign's text gets the class text's ID.
    Element* pSignRow = pCharacter->CreateBlock(g_idMenuStatReview_birth_layout, false);
    pSignRow->m_fWidthProportional = 1.0f;
    pSignRow->SetAutoHeight(true);
    pSignRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pSignRow->SetProperty(UI_PROPERTY_ALIGN_Y, FloatValue(0.5f), 2);
    Element* pSignButton = pSignRow->CreateWidget(UI_PROPERTY_NULL, UI_CreatePartButton, false);
    pSignButton->SetText(SETTING_TEXT(GMST_sBirthSign));
    pSignButton->SetProperty(UI_PROPERTY_CLICK, (int)UI_StatReviewBackC, 0x20);
    pSignButton->SetProperty((Property)(unsigned short)g_idMenuStatReview_message, IntegerValue(0), 1);
    Element* pSign = pSignRow->CreateLabel(g_idMenuStatReview_class, g_szEmptyString, false, false);
    if (g_pWorldController->GetMobilePlayer()->m_pBirthsign) {
        pSign->SetText(((NamedRecord*)g_pWorldController->GetMobilePlayer()->m_pBirthsign)->GetName());
    }
    pSign->SetProperty(UI_PROPERTY_HELP, (int)UI_ShowStatReviewCharacterHelp, 0x20);
    pSign->SetProperty((Property)(unsigned short)g_idMenuStatReview_message, IntegerValue(0), 1);

    Element* pVitals = pLeft->CreateNif(g_idMenuStatReview_mini_frame, "menu_thin_border.NIF", false);
    pVitals->SetProperty(UI_PROPERTY_FLOW, IntegerValue(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pVitals->SetProperty(UI_PROPERTY_BORDER, IntegerValue(4), 1);
    pVitals->SetProperty(UI_PROPERTY_PADDING, IntegerValue(4), 1);
    pVitals->m_fWidthProportional = 1.0f;
    pVitals->SetAutoHeight(true);

    Element* pHealthRow = pVitals->CreateBlock(g_idMenuStatReview_health_layout, false);
    pHealthRow->m_fWidthProportional = 1.0f;
    pHealthRow->SetAutoWidth(true);
    pHealthRow->SetAutoHeight(true);
    pHealthRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pHealthRow->SetProperty(UI_PROPERTY_ALIGN_Y, FloatValue(0.5f), 2);
    const char* pcHealth = SETTING_TEXT(GMST_sHealth);
    Element* pHealthLabel = pHealthRow->CreateLabel(UI_RegisterID("Health"), pcHealth, false, false);
    pHealthLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewMessageClick, 0x20);
    pHealthLabel->SetProperty((Property)(unsigned short)g_idMenuStatReview_message, IntegerValue(0), 1);
    Element* pHealthBar = pHealthRow->CreateWidget(g_idMenuStatReview_health_fillbar, UI_CreatePartFillbar, false);
    pHealthBar->SetProperty((Property)(unsigned short)g_idPartFillbar_show_text, IntegerValue(UI_PROPERTY_TRUE), 0x10);
    pHealthBar->SetProperty(UI_PROPERTY_WIDTH, IntegerValue(130), 1);
    pHealthBar->SetProperty(UI_PROPERTY_HEIGHT, IntegerValue(18), 1);
    pHealthBar->SetProperty((Property)(unsigned short)g_idMenuStatReview_message, IntegerValue(0), 1);
    SetBarColour(pHealthBar, UI_PROPERTY_HEALTH_COLOR);

    Element* pMagickaRow = pVitals->CreateBlock(g_idMenuStatReview_magica_layout, false);
    pMagickaRow->m_fWidthProportional = 1.0f;
    pMagickaRow->SetAutoHeight(true);
    pMagickaRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pMagickaRow->SetProperty(UI_PROPERTY_ALIGN_Y, FloatValue(0.5f), 2);
    const char* pcMagicka = SETTING_TEXT(GMST_sMagic);
    Element* pMagickaLabel = pMagickaRow->CreateLabel(UI_RegisterID("Magica"), pcMagicka, false, false);
    pMagickaLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewMessageClick, 0x20);
    pMagickaLabel->SetProperty((Property)(unsigned short)g_idMenuStatReview_message, IntegerValue(1), 1);
    Element* pMagickaBar = pMagickaRow->CreateWidget(g_idMenuStatReview_magic_fillbar, UI_CreatePartFillbar, false);
    pMagickaBar->SetProperty((Property)(unsigned short)g_idPartFillbar_show_text, IntegerValue(UI_PROPERTY_TRUE), 0x10);
    pMagickaBar->SetProperty(UI_PROPERTY_WIDTH, IntegerValue(130), 1);
    pMagickaBar->SetProperty(UI_PROPERTY_HEIGHT, IntegerValue(18), 1);
    pMagickaBar->SetProperty((Property)(unsigned short)g_idMenuStatReview_message, IntegerValue(1), 1);
    SetBarColour(pMagickaBar, UI_PROPERTY_MAGIC_COLOR);

    Element* pFatigueRow = pVitals->CreateBlock(g_idMenuStatReview_fatigue_layout, false);
    pFatigueRow->m_fWidthProportional = 1.0f;
    pFatigueRow->SetAutoHeight(true);
    pFatigueRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pFatigueRow->SetProperty(UI_PROPERTY_ALIGN_Y, FloatValue(0.5f), 2);
    const char* pcFatigue = SETTING_TEXT(GMST_sFatigue);
    Element* pFatigueLabel = pFatigueRow->CreateLabel(UI_RegisterID("Fatigue"), pcFatigue, false, false);
    pFatigueLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewMessageClick, 0x20);
    pFatigueLabel->SetProperty((Property)(unsigned short)g_idMenuStatReview_message, IntegerValue(2), 1);
    Element* pFatigueBar = pFatigueRow->CreateWidget(g_idMenuStatReview_fatigue_fillbar, UI_CreatePartFillbar, false);
    pFatigueBar->SetProperty((Property)(unsigned short)g_idPartFillbar_show_text, IntegerValue(UI_PROPERTY_TRUE), 0x10);
    pFatigueBar->SetProperty(UI_PROPERTY_WIDTH, IntegerValue(130), 1);
    pFatigueBar->SetProperty(UI_PROPERTY_HEIGHT, IntegerValue(18), 1);
    pFatigueBar->SetProperty((Property)(unsigned short)g_idMenuStatReview_message, IntegerValue(2), 1);
    SetBarColour(pFatigueBar, UI_PROPERTY_FATIGUE_COLOR);

    Element* pAttributes = pLeft->CreateNif(UI_PROPERTY_NULL, "menu_thin_border.NIF", false);
    pAttributes->SetProperty(UI_PROPERTY_FLOW, IntegerValue(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pAttributes->SetProperty(UI_PROPERTY_BORDER, IntegerValue(4), 1);
    pAttributes->SetProperty(UI_PROPERTY_PADDING, IntegerValue(4), 1);
    pAttributes->m_fWidthProportional = 1.0f;
    pAttributes->SetAutoHeight(true);

    Element* pStrengthRow = pAttributes->CreateBlock(g_idMenuStatReview_attribute_layout_strength, false);
    pStrengthRow->m_fWidthProportional = 1.0f;
    pStrengthRow->SetAutoHeight(true);
    pStrengthRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pStrengthRow->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    pStrengthRow->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(0), 1);
    Element* pStrengthLabel = pStrengthRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength), false, false);
    pStrengthLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    pStrengthLabel->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(0), 1);
    pStrengthRow->CreateLabel(g_idMenuStatReview_attribute_strength, g_szEmptyString, false, false);

    Element* pIntelligenceRow = pAttributes->CreateBlock(g_idMenuStatReview_attribute_layout_intellegence, false);
    pIntelligenceRow->m_fWidthProportional = 1.0f;
    pIntelligenceRow->SetAutoHeight(true);
    pIntelligenceRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pIntelligenceRow->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    Element* pIntelligenceLabel = pIntelligenceRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength + 1), false, false);
    pIntelligenceRow->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(1), 1);
    pIntelligenceLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    pIntelligenceLabel->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(1), 1);
    pIntelligenceRow->CreateLabel(g_idMenuStatReview_attribute_intellegence, g_szEmptyString, false, false);

    Element* pWillpowerRow = pAttributes->CreateBlock(g_idMenuStatReview_attribute_layout_willpower, false);
    pWillpowerRow->m_fWidthProportional = 1.0f;
    pWillpowerRow->SetAutoHeight(true);
    pWillpowerRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pWillpowerRow->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    Element* pWillpowerLabel = pWillpowerRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength + 2), false, false);
    pWillpowerRow->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(2), 1);
    pWillpowerLabel->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(2), 1);
    pWillpowerLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    pWillpowerRow->CreateLabel(g_idMenuStatReview_attribute_willpower, g_szEmptyString, false, false);

    Element* pAgilityRow = pAttributes->CreateBlock(g_idMenuStatReview_attribute_layout_agility, false);
    pAgilityRow->m_fWidthProportional = 1.0f;
    pAgilityRow->SetAutoHeight(true);
    pAgilityRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pAgilityRow->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    Element* pAgilityLabel = pAgilityRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength + 3), false, false);
    pAgilityRow->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(3), 1);
    pAgilityLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    pAgilityLabel->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(3), 1);
    pAgilityRow->CreateLabel(g_idMenuStatReview_attribute_agility, g_szEmptyString, false, false);

    Element* pSpeedRow = pAttributes->CreateBlock(g_idMenuStatReview_attribute_layout_speed, false);
    pSpeedRow->m_fWidthProportional = 1.0f;
    pSpeedRow->SetAutoHeight(true);
    pSpeedRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pSpeedRow->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    Element* pSpeedLabel = pSpeedRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength + 4), false, false);
    pSpeedRow->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(4), 1);
    pSpeedLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    pSpeedLabel->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(4), 1);
    pSpeedRow->CreateLabel(g_idMenuStatReview_attribute_speed, g_szEmptyString, false, false);

    Element* pEnduranceRow = pAttributes->CreateBlock(g_idMenuStatReview_attribute_layout_endurance, false);
    pEnduranceRow->m_fWidthProportional = 1.0f;
    pEnduranceRow->SetAutoHeight(true);
    pEnduranceRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pEnduranceRow->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    Element* pEnduranceLabel = pEnduranceRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength + 5), false, false);
    pEnduranceRow->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(5), 1);
    pEnduranceLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    pEnduranceLabel->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(5), 1);
    pEnduranceRow->CreateLabel(g_idMenuStatReview_attribute_endurance, g_szEmptyString, false, false);

    Element* pPersonalityRow = pAttributes->CreateBlock(g_idMenuStatReview_attribute_layout_personality, false);
    pPersonalityRow->m_fWidthProportional = 1.0f;
    pPersonalityRow->SetAutoHeight(true);
    pPersonalityRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pPersonalityRow->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    Element* pPersonalityLabel = pPersonalityRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength + 6), false, false);
    pPersonalityRow->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(6), 1);
    pPersonalityLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    pPersonalityLabel->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(6), 1);
    pPersonalityRow->CreateLabel(g_idMenuStatReview_attribute_personality, g_szEmptyString, false, false);

    Element* pLuckRow = pAttributes->CreateBlock(g_idMenuStatReview_attribute_layout_luck, false);
    pLuckRow->m_fWidthProportional = 1.0f;
    pLuckRow->SetAutoHeight(true);
    pLuckRow->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(-1.0f), 2);
    pLuckRow->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    Element* pLuckLabel = pLuckRow->CreateLabel(UI_PROPERTY_NULL, SETTING_TEXT(GMST_sAttributeStrength + 7), false, false);
    pLuckRow->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(7), 1);
    pLuckLabel->SetProperty(UI_PROPERTY_HELP, (int)UI_StatReviewAttributeClick, 0x20);
    pLuckLabel->SetProperty((Property)(unsigned short)g_idMenuStatReview_attribute_strength, IntegerValue(7), 1);
    pLuckRow->CreateLabel(g_idMenuStatReview_attribute_luck, g_szEmptyString, false, false);

    Element* pRight = pMain->CreateBlock(UI_PROPERTY_NULL, false);
    pRight->m_fWidthProportional = 1.0f;
    pRight->SetHeight(360);
    pRight->SetProperty(UI_PROPERTY_FLOW, IntegerValue(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    Element* pScroll = pRight->CreateWidget(g_idMenuStatReview_scroll_pane, UI_CreatePartHorizontalScrollPane, false);
    pScroll->m_fWidthProportional = 1.0f;
    SetMaxHeight(pScroll, 360);
    pScroll->m_iBorderAllSides = 4;

    Element* pButtons = pMenu->CreateBlock(UI_PROPERTY_NULL, false);
    pButtons->m_fWidthProportional = 1.0f;
    pButtons->SetAutoHeight(true);
    pButtons->SetProperty(UI_PROPERTY_ALIGN_X, FloatValue(1.0f), 2);
    Element* pBack = pButtons->CreateWidget(g_idMenuStatReview_BackButton, UI_CreatePartButton, false);
    pBack->SetText(SETTING_TEXT(GMST_sBack));
    pBack->SetProperty(UI_PROPERTY_BORDER, IntegerValue(4), 1);
    pBack->SetProperty(UI_PROPERTY_CLICK, (int)UI_CloseStatReviewThenNext, 0x20);
    Element* pOk = pButtons->CreateWidget(g_idMenuStatReview_Okbutton, UI_CreatePartButton, false);
    pOk->SetText(SETTING_TEXT(GMST_sOK));
    pOk->SetProperty(UI_PROPERTY_BORDER, IntegerValue(4), 1);
    pOk->SetProperty(UI_PROPERTY_CLICK, (int)UI_CloseServiceMenu, 0x20);
}
