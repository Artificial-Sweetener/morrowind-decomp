// The dialogue menu (MenuDialog): what its source files share. Function names
// are working names unless marked.
#ifndef GAME_MENU_DIALOG_H
#define GAME_MENU_DIALOG_H

#include <game/dialogue.h>
#include <game/font.h>
#include <game/game_setting_ids.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/ui.h>
#include <game/world_controller.h>

// How UI_CreateResponseText shows a line. Working names.
enum DialogueResponseType {
    RESPONSE_TEXT = 0,                 // with links; the topic list is refreshed
    RESPONSE_HEADER = 1,               // the name of a topic or service
    RESPONSE_ANSWER = 2,               // an answer the player can click
    RESPONSE_QUESTION = 3,
    RESPONSE_NOTIFY = 4,
    RESPONSE_TEXT_ONLY = 5             // RESPONSE_TEXT without the refresh
};

// Game settings only this menu uses (the others are in game_setting_ids.h).
enum {
    GMST_sServiceRefusal = 0x24B,
    GMST_sDialogMenu1 = 0x28D,
    GMST_sCompanionShare = 0x374
};

// Entries of DIALOGUE_PERSUASION, by the names the game gives them.
enum {
    PERSUASION_INFO_REFUSAL = 0,
    PERSUASION_SERVICE_REFUSAL = 7
};

// The actor the player is talking to.
extern MobileActor* g_pDialogueActor;               // 0x007d356c
// The only answer left to choose is "Goodbye", which closes the menu.
extern bool g_bGoodbyeChoice;                       // 0x007d3568

extern UI_ID g_idMenuDialog_answer;                 // 0x007d3420: the answer chosen, or -1
extern UI_ID g_idMenuDialog_answer_block;           // 0x007d3430
extern UI_ID g_idMenuDialog_disposition;            // 0x007d3544
extern UI_ID g_idMenuDialog_divider;                // 0x007d3530
extern UI_ID g_idMenuDialog_perm_disposition;       // 0x007d34fc
extern UI_ID g_idMenuDialog_persuasion;             // 0x007d3488
extern UI_ID g_idMenuDialog_scroll_pane;            // 0x007d34d0
extern UI_ID g_idMenuDialog_service_barter;         // 0x007d34b0
extern UI_ID g_idMenuDialog_service_companion;      // 0x007d3448
extern UI_ID g_idMenuDialog_service_enchanting;     // 0x007d3560
extern UI_ID g_idMenuDialog_service_repair;         // 0x007d3422
extern UI_ID g_idMenuDialog_service_spellmaking;    // 0x007d3482
extern UI_ID g_idMenuDialog_service_spells;         // 0x007d3474
extern UI_ID g_idMenuDialog_service_training;       // 0x007d3440
extern UI_ID g_idMenuDialog_service_travel;         // 0x007d3410
extern UI_ID g_idMenuDialog_start_disposition;      // 0x007d3486
extern UI_ID g_idMenuDialog_topics_pane;            // 0x007d3494
extern UI_ID g_idMenuPersuasion;                    // 0x007d5050
extern UI_ID g_idPartScrollPane_outer_frame;        // 0x007d81c0
extern UI_ID g_idPartScrollPane_pane;               // 0x007d821c
extern UI_ID g_idPartScrollPane_vert_scrollbar;     // 0x007d81cc
extern UI_ID g_idPartTextSelect_idle_color;         // 0x007d8384

extern "C" void UI_CreatePartTextSelect();          // 0x0064c180
void LoadMenuPosition(Element* pMenu, int iArg);    // 0x005972c0
void UI_ScrollSetCurrent(Element* pScroll, int iCurrent);   // 0x00649da0

void UI_SetupDialogMenu(Element* pMenu);            // 0x005bdc20
void UI_BuildDialogMenu(Element* pMenu);            // 0x005bdd90
// Shows the topics and services the actor has, hiding the others. MWSE name.
void UI_UpdateTopicsList();                         // 0x005be6c0
// Shows a topic in the list, adding it if it is not there yet.
void UI_AddDialogueTopic(Element* pPane, UI_ID idTopic, const char* pcName, Dialogue* pTopic, UIEventCallback pfnClick);   // 0x005bed90
// Asks the actor about a topic.
void UI_SelectDialogueLink(MobileActor* pActor, Dialogue* pTopic);   // 0x005c0960

// The clicks on the services and other buttons.
bool UI_DialoguePersuasionClick();                  // 0x005bef00
bool UI_DialogueBarterClick(Element* pElement);     // 0x005befd0
bool UI_DialogueRepairClick(Element* pElement);     // 0x005bf130
bool UI_DialogueSpellsClick(Element* pElement);     // 0x005bf210
bool UI_DialogueTrainingClick(Element* pElement);   // 0x005bf2f0
bool UI_DialogueTravelClick(Element* pElement);     // 0x005bf3f0
bool UI_DialogueSpellmakingClick(Element* pElement);   // 0x005bf4d0
bool UI_DialogueEnchantingClick(Element* pElement); // 0x005bf5e0
bool UI_DialogueShareClick(Element* pElement);      // 0x005bf6f0
bool UI_DialogueAnswerClick(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);   // 0x005c0410

// "Goodbye", which also forgets what the visit did to the disposition.
bool UI_DialogueByeClick(Element* pElement, int iEvent, int iData0, int iData1, Element* pSource);   // 0x005bf7c0

// The height of a line in the menus' font.
static inline float UI_LineHeight() {
    return ((Font*)g_pWorldController->m_apFonts[0])->m_fLineHeight;
}

static inline void UI_SetIntegerOf(Element* pElement, UI_ID idProperty, int iValue) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    pElement->SetProperty((Property)(unsigned short)idProperty, kValue, 1);
}

// The same for a property whose value is a property (a colour, or true or false).
static inline void UI_SetPropertyOf(Element* pElement, UI_ID idProperty, int eValue) {
    PropertyValue kValue;
    kValue.m_iInteger = eValue;
    pElement->SetProperty((Property)(unsigned short)idProperty, kValue, UI_PROPERTY_TYPE_PROPERTY);
}

// And for the properties every element has.
static inline void UI_SetStandardProperty(Element* pElement, Property eProperty, int iValue, int iType) {
    PropertyValue kValue;
    kValue.m_iInteger = iValue;
    pElement->SetProperty(eProperty, kValue, iType);
}

// ShowDialogueMessage, inline.
static inline void UI_ShowInDialogueMenu(const char* pcText, int iType, int iAnswer) {
    Element* pMenu = UI_FindMenu(g_idMenuDialog);
    UI_CreateResponseText(pMenu, pcText, iType, iAnswer);
}

#endif // GAME_MENU_DIALOG_H
