// Building the book menu. Function names are working names.
#include <game/ui.h>

extern UI_ID g_idMenuMulti_uses_small_help;         // 0x007d4ae8
extern UI_ID g_idPartNonDragMenu_main;              // 0x007d7e50
extern UI_ID g_idMenuBook;                          // 0x007d2a18
extern UI_ID g_idMenuBook_page_1;                   // 0x007d2a4a
extern UI_ID g_idMenuBook_page_2;                   // 0x007d2a4c
extern UI_ID g_idMenuBook_page_number_1;            // 0x007d2aea
extern UI_ID g_idMenuBook_page_number_2;            // 0x007d2a74
extern UI_ID g_idMenuBook_buttons_left;             // 0x007d2a00
extern UI_ID g_idMenuBook_buttons_right;            // 0x007d2acc
extern UI_ID g_idMenuBook_button_take;              // 0x007d2a1a
extern UI_ID g_idMenuBook_button_take_idle;         // 0x007d29c8
extern UI_ID g_idMenuBook_button_take_over;         // 0x007d29ca
extern UI_ID g_idMenuBook_button_take_pressed;      // 0x007d29e4
extern UI_ID g_idMenuBook_button_prev;              // 0x007d29da
extern UI_ID g_idMenuBook_button_prev_idle;         // 0x007d2ab4
extern UI_ID g_idMenuBook_button_prev_over;         // 0x007d29d8
extern UI_ID g_idMenuBook_button_prev_pressed;      // 0x007d2afc
extern UI_ID g_idMenuBook_button_next;              // 0x007d29f6
extern UI_ID g_idMenuBook_button_next_idle;         // 0x007d2a20
extern UI_ID g_idMenuBook_button_next_over;         // 0x007d29f4
extern UI_ID g_idMenuBook_button_next_pressed;      // 0x007d2ad4
extern UI_ID g_idMenuBook_button_close;             // 0x007d2a48
extern UI_ID g_idMenuBook_journal_idle;             // 0x007d2aac
extern UI_ID g_idMenuBook_journal_over;             // 0x007d29d4
extern UI_ID g_idMenuBook_journal_pressed;          // 0x007d2a84

void __cdecl UI_CreatePartNonDragMenu();            // 0x00642550
void __cdecl UI_IsConsoleEvent();                   // 0x0058f790
bool UI_TakeBook();                                 // 0x005adb30
bool UI_BookPreviousPage();                         // 0x005ac8c0
bool UI_BookNextPage();                             // 0x005ac970
bool UI_CloseBook();                                // 0x005ac7f0
// Shows the picture for the state a button of the book or the journal is in.
bool UI_BookMenuButtonState(Element* pElement, unsigned short usEvent, int iA, int iB, Element* pSource);   // 0x005ac5c0
int GetGameLanguage();                              // 0x004678f0: working name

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

void UI_BuildBookMenu(Element* pMenu) {             // 0x005ab6c0
    Element* pParent = pMenu->m_pParent;
    pMenu->ReleaseContents(1);
    pMenu->Reinitialize();
    pMenu->ReattachToParent(pParent);
    pMenu->TimingUpdate();
    pMenu->CreateWidget(g_idMenuBook, (int)UI_CreatePartNonDragMenu, 1);
    pMenu->SetProperty(UI_PROPERTY_USE_GLOBAL_ALPHA, ValueOf(UI_PROPERTY_FALSE), 0x10);
    pMenu->SetProperty(UI_PROPERTY_UNFOCUS, (int)UI_IsConsoleEvent, 0x20);
    pMenu->m_fAlpha = 0.0f;
    pMenu->m_bFlagColourChanged = true;
    pMenu->SetAutoWidth(false);
    pMenu->SetAutoHeight(false);
    pMenu->m_iPaddingAllSides = 4;
    pMenu->SetProperty((Property)(unsigned short)g_idMenuMulti_uses_small_help, ValueOf(UI_PROPERTY_TRUE), 0x10);
    pMenu->SetWidth(595);
    pMenu->SetHeight(408);
    Element* pMain = UI_GetNonDragMenuMain(pMenu);
    Element* pBook = pMain->CreateNif(g_idPartNonDragMenu_main, "Menu_Book.NIF", true);
    pBook->SetProperty(UI_PROPERTY_SCALE, ValueOf(UI_PROPERTY_TRUE), 0x10);
    pBook->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pBook->m_fWidthProportional = 1.0f;
    pBook->m_fHeightProportional = 1.0f;
    pBook->SetAutoWidth(false);
    pBook->SetAutoHeight(false);

    Element* pPages = pBook->CreateRect(UI_PROPERTY_NULL, false, false);
    pPages->m_fAlpha = 0.0f;
    pPages->m_bFlagColourChanged = true;
    pPages->m_fWidthProportional = 1.0f;
    pPages->SetAutoHeight(true);
    pPages->m_iBorderTop = 15;
    Element* pFrame1 = pPages->CreateBlock(UI_PROPERTY_NULL, false);
    pFrame1->m_fWidthProportional = 1.0f;
    pFrame1->m_fHeightProportional = 1.0f;
    pFrame1->SetAutoHeight(true);
    pFrame1->m_iPaddingLeft = 20;
    pFrame1->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.5f), 2);
    Element* pPage1 = pFrame1->CreateBlock(g_idMenuBook_page_1, false);
    pPage1->SetWidth(250);
    pPage1->SetHeight(328);
    pPage1->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pPage1->SetProperty(UI_PROPERTY_WRAP_TEXT, ValueOf(UI_PROPERTY_TRUE), 0x10);
    Element* pFrame2 = pPages->CreateBlock(UI_PROPERTY_NULL, false);
    pFrame2->m_fWidthProportional = 1.0f;
    pFrame2->m_fHeightProportional = 1.0f;
    pFrame2->SetAutoHeight(true);
    pFrame2->m_iPaddingRight = 20;
    pFrame2->m_iPaddingLeft = 10;
    pFrame2->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.5f), 2);
    Element* pPage2 = pFrame2->CreateBlock(g_idMenuBook_page_2, false);
    pPage2->SetWidth(250);
    pPage2->SetHeight(328);
    pPage2->SetProperty(UI_PROPERTY_FLOW, ValueOf(UI_PROPERTY_TOP_TO_BOTTOM), 0x10);
    pPage2->SetProperty(UI_PROPERTY_WRAP_TEXT, ValueOf(UI_PROPERTY_TRUE), 0x10);

    Element* pButtons = pBook->CreateBlock(UI_PROPERTY_NULL, false);
    pButtons->m_fWidthProportional = 1.0f;
    pButtons->m_fHeightProportional = 1.0f;
    Element* pLeft = pButtons->CreateBlock(g_idMenuBook_buttons_left, false);
    pLeft->m_fWidthProportional = 1.0f;
    pLeft->m_fHeightProportional = 1.0f;
    Element* pTakeFrame = pLeft->CreateBlock(UI_PROPERTY_NULL, false);
    pTakeFrame->m_fWidthProportional = 1.0f;
    pTakeFrame->m_fHeightProportional = 1.0f;
    pTakeFrame->SetAutoWidth(true);
    pTakeFrame->SetAutoHeight(true);
    pTakeFrame->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(1.0f), 2);
    pTakeFrame->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    Element* pTake = pTakeFrame->CreateBlock(g_idMenuBook_button_take, false);
    pTake->SetWidth(57);
    pTake->SetAutoHeight(true);
    pTake->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(1.0f), 2);
    pTake->SetProperty(UI_PROPERTY_CLICK, (int)UI_TakeBook, 0x20);
    pTake->SetProperty(UI_PROPERTY_IDLE, (int)UI_BookMenuButtonState, 0x20);
    pTake->SetProperty(UI_PROPERTY_OVER, (int)UI_BookMenuButtonState, 0x20);
    pTake->SetProperty(UI_PROPERTY_PRESSED, (int)UI_BookMenuButtonState, 0x20);
    int iWidth;
    switch (GetGameLanguage()) {
    default:
        iWidth = 40;
        break;
    case 2:
        iWidth = 63;
        pTake->SetWidth(67);
        break;
    }
    Element* pTakeIdle = pTake->CreateImage(g_idMenuBook_button_take_idle, "Textures\\Tx_menubook_take_idle.tga", false);
    pTakeIdle->SetWidth(iWidth);
    pTakeIdle->SetHeight(24);
    pTakeIdle->m_bFlagConsumeMouseEvents = false;
    Element* pTakeOver = pTake->CreateImage(g_idMenuBook_button_take_over, "Textures\\Tx_menubook_take_over.tga", false);
    pTakeOver->SetWidth(iWidth);
    pTakeOver->SetHeight(24);
    pTakeOver->m_bFlagConsumeMouseEvents = false;
    Element* pTakePressed = pTake->CreateImage(g_idMenuBook_button_take_pressed, "Textures\\Tx_menubook_take_pressed.tga", false);
    pTakePressed->SetWidth(iWidth);
    pTakePressed->SetHeight(24);
    pTakePressed->m_bFlagConsumeMouseEvents = false;
    Element* pNumberFrame1 = pLeft->CreateBlock(UI_PROPERTY_NULL, false);
    pNumberFrame1->SetWidth(100);
    pNumberFrame1->m_fHeightProportional = 1.0f;
    pNumberFrame1->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    pNumberFrame1->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.5f), 2);
    pNumberFrame1->SetProperty(UI_PROPERTY_WRAP_TEXT, ValueOf(UI_PROPERTY_TRUE), 0x10);
    Element* pNumber1 = pNumberFrame1->CreateLabel(g_idMenuBook_page_number_1, "1", true, false);
    pNumber1->SetPaletteColour(UI_PROPERTY_BLACK_COLOR);
    pNumber1->SetProperty(UI_PROPERTY_JUSTIFY, ValueOf(UI_PROPERTY_CENTER), 0x10);
    Element* pPreviousFrame = pLeft->CreateBlock(UI_PROPERTY_NULL, false);
    pPreviousFrame->m_fWidthProportional = 1.0f;
    pPreviousFrame->m_fHeightProportional = 1.0f;
    pPreviousFrame->SetAutoWidth(true);
    pPreviousFrame->SetAutoHeight(true);
    pPreviousFrame->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.0f), 2);
    pPreviousFrame->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    Element* pPrevious = pPreviousFrame->CreateBlock(g_idMenuBook_button_prev, false);
    pPrevious->SetWidth(57);
    pPrevious->SetAutoHeight(true);
    pPrevious->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.0f), 2);
    pPrevious->SetProperty(UI_PROPERTY_CLICK, (int)UI_BookPreviousPage, 0x20);
    pPrevious->SetProperty(UI_PROPERTY_IDLE, (int)UI_BookMenuButtonState, 0x20);
    pPrevious->SetProperty(UI_PROPERTY_OVER, (int)UI_BookMenuButtonState, 0x20);
    pPrevious->SetProperty(UI_PROPERTY_PRESSED, (int)UI_BookMenuButtonState, 0x20);
    switch (GetGameLanguage()) {
    default:
        iWidth = 41;
        break;
    case 2:
        iWidth = 52;
        pPrevious->SetWidth(67);
        break;
    case 1:
        iWidth = 76;
        pPrevious->SetWidth(76);
        break;
    }
    Element* pPreviousIdle = pPrevious->CreateImage(g_idMenuBook_button_prev_idle, "Textures\\Tx_menubook_prev_idle.tga", false);
    pPreviousIdle->SetWidth(iWidth);
    pPreviousIdle->SetHeight(24);
    pPreviousIdle->m_bFlagConsumeMouseEvents = false;
    Element* pPreviousOver = pPrevious->CreateImage(g_idMenuBook_button_prev_over, "Textures\\Tx_menubook_prev_over.tga", false);
    pPreviousOver->SetWidth(iWidth);
    pPreviousOver->SetHeight(24);
    pPreviousOver->m_bFlagConsumeMouseEvents = false;
    Element* pPreviousPressed = pPrevious->CreateImage(g_idMenuBook_button_prev_pressed, "Textures\\Tx_menubook_prev_pressed.tga", false);
    pPreviousPressed->SetWidth(iWidth);
    pPreviousPressed->SetHeight(24);
    pPreviousPressed->m_bFlagConsumeMouseEvents = false;

    Element* pRight = pButtons->CreateBlock(g_idMenuBook_buttons_right, false);
    pRight->m_fWidthProportional = 1.0f;
    pRight->m_fHeightProportional = 1.0f;
    Element* pNextFrame = pRight->CreateBlock(UI_PROPERTY_NULL, false);
    pNextFrame->m_fWidthProportional = 1.0f;
    pNextFrame->m_fHeightProportional = 1.0f;
    pNextFrame->SetAutoWidth(true);
    pNextFrame->SetAutoHeight(true);
    pNextFrame->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(1.0f), 2);
    pNextFrame->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    Element* pNext = pNextFrame->CreateBlock(g_idMenuBook_button_next, false);
    pNext->SetWidth(57);
    pNext->SetAutoHeight(true);
    pNext->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(1.0f), 2);
    pNext->SetProperty(UI_PROPERTY_CLICK, (int)UI_BookNextPage, 0x20);
    pNext->SetProperty(UI_PROPERTY_IDLE, (int)UI_BookMenuButtonState, 0x20);
    pNext->SetProperty(UI_PROPERTY_OVER, (int)UI_BookMenuButtonState, 0x20);
    pNext->SetProperty(UI_PROPERTY_PRESSED, (int)UI_BookMenuButtonState, 0x20);
    switch (GetGameLanguage()) {
    default:
        iWidth = 42;
        break;
    case 2:
        iWidth = 29;
        break;
    case 1:
        iWidth = 62;
        pNext->SetWidth(62);
        break;
    }
    Element* pNextIdle = pNext->CreateImage(g_idMenuBook_button_next_idle, "Textures\\Tx_menubook_next_idle.tga", false);
    pNextIdle->SetWidth(iWidth);
    pNextIdle->SetHeight(24);
    pNextIdle->m_bFlagConsumeMouseEvents = false;
    Element* pNextOver = pNext->CreateImage(g_idMenuBook_button_next_over, "Textures\\Tx_menubook_next_over.tga", false);
    pNextOver->SetWidth(iWidth);
    pNextOver->SetHeight(24);
    pNextOver->m_bFlagConsumeMouseEvents = false;
    Element* pNextPressed = pNext->CreateImage(g_idMenuBook_button_next_pressed, "Textures\\Tx_menubook_next_pressed.tga", false);
    pNextPressed->SetWidth(iWidth);
    pNextPressed->SetHeight(24);
    pNextPressed->m_bFlagConsumeMouseEvents = false;
    Element* pNumberFrame2 = pRight->CreateBlock(UI_PROPERTY_NULL, false);
    pNumberFrame2->SetWidth(100);
    pNumberFrame2->m_fHeightProportional = 1.0f;
    pNumberFrame2->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    pNumberFrame2->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.5f), 2);
    pNumberFrame2->SetProperty(UI_PROPERTY_WRAP_TEXT, ValueOf(UI_PROPERTY_TRUE), 0x10);
    Element* pNumber2 = pNumberFrame2->CreateLabel(g_idMenuBook_page_number_2, "2", true, false);
    pNumber2->SetPaletteColour(UI_PROPERTY_BLACK_COLOR);
    pNumber2->SetProperty(UI_PROPERTY_JUSTIFY, ValueOf(UI_PROPERTY_CENTER), 0x10);
    Element* pCloseFrame = pRight->CreateBlock(UI_PROPERTY_NULL, false);
    pCloseFrame->m_fWidthProportional = 1.0f;
    pCloseFrame->m_fHeightProportional = 1.0f;
    pCloseFrame->SetAutoWidth(true);
    pCloseFrame->SetAutoHeight(true);
    pCloseFrame->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.0f), 2);
    pCloseFrame->SetProperty(UI_PROPERTY_ALIGN_Y, ValueOf(0.5f), 2);
    Element* pClose = pCloseFrame->CreateBlock(g_idMenuBook_button_close, false);
    pClose->SetWidth(57);
    pClose->SetAutoHeight(true);
    pClose->SetProperty(UI_PROPERTY_ALIGN_X, ValueOf(0.0f), 2);
    pClose->SetProperty(UI_PROPERTY_CLICK, (int)UI_CloseBook, 0x20);
    pClose->SetProperty(UI_PROPERTY_IDLE, (int)UI_BookMenuButtonState, 0x20);
    pClose->SetProperty(UI_PROPERTY_OVER, (int)UI_BookMenuButtonState, 0x20);
    pClose->SetProperty(UI_PROPERTY_PRESSED, (int)UI_BookMenuButtonState, 0x20);
    switch (GetGameLanguage()) {
    default:
        iWidth = 45;
        break;
    case 2:
        iWidth = 74;
        pClose->SetWidth(77);
        break;
    }
    Element* pCloseIdle = pClose->CreateImage(g_idMenuBook_journal_idle, "Textures\\Tx_menubook_close_idle.tga", false);
    pCloseIdle->SetWidth(iWidth);
    pCloseIdle->SetHeight(24);
    pCloseIdle->m_bFlagConsumeMouseEvents = false;
    Element* pCloseOver = pClose->CreateImage(g_idMenuBook_journal_over, "Textures\\Tx_menubook_close_over.tga", false);
    pCloseOver->SetWidth(iWidth);
    pCloseOver->SetHeight(24);
    pCloseOver->m_bFlagConsumeMouseEvents = false;
    Element* pClosePressed = pClose->CreateImage(g_idMenuBook_journal_pressed, "Textures\\Tx_menubook_close_pressed.tga", false);
    pClosePressed->SetWidth(iWidth);
    pClosePressed->SetHeight(24);
    pClosePressed->m_bFlagConsumeMouseEvents = false;
    pMenu->PerformLayout(1);
    pMenu->TimingUpdate();

    UI_ID aidHidden[8] = {
        g_idMenuBook_button_take_over, g_idMenuBook_button_take_pressed,
        g_idMenuBook_button_prev_over, g_idMenuBook_button_prev_pressed,
        g_idMenuBook_button_next_over, g_idMenuBook_button_next_pressed,
        g_idMenuBook_journal_over, g_idMenuBook_journal_pressed
    };
    for (int i = 0; i < 8; i++) {
        Element* pPicture = pMenu->FindChild(aidHidden[i]);
        if (pPicture) pPicture->SetVisible(false);
    }
}
