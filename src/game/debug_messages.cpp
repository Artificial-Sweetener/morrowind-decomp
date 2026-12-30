// The game's own error and warning messages. They go to Warnings.txt and into a
// message box: the game's own one while its menus can be shown, else Windows'.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/game.h>
#include <game/global_variable.h>
#include <game/input_controller.h>
#include <game/load_screen_manager.h>
#include <game/mouse_controller.h>
#include <game/node_transform.h>
#include <game/ui.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

int UI_GetMessageBoxButton();                   // 0x005f2160: -1 until one is clicked
void ResetUnknown7B88C0();                      // 0x005f2170: forgets the clicked button
void UI_UpdateMenuMode();                        // 0x00594d80
void LoadMessageTexts();                        // 0x00476cf0

extern char g_acProgramFlowText[260];           // 0x007c8b7c: the "Yes" button
extern char g_acProgrammerText[260];            // 0x007c8e58: the "No" button
extern char g_acWarningText[260];               // 0x007c8d14: "Continue running executable?"
extern char g_acErrorSaveName[100];             // 0x007c8b14: the game saved when an error ends the program; working name
extern bool g_bErrorSaveNameRead;               // 0x007c8f70: working name
extern bool g_bIgnoreAllWarnings;               // 0x007c8f72: "Yes to All" was chosen; working name

inline LoadScreenManager* Game::GetLoadScreenManager() { return m_pLoadScreenManager; }   // 0x0050f8d0 is the copy that is called

// Adds a message to the end of Warnings.txt.
static inline void AppendToWarningsFile(const char* pcText) {
    DWORD dwWritten;
    HANDLE hFile = CreateFileA("Warnings.txt", GENERIC_READ | GENERIC_WRITE, 0, 0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (hFile != INVALID_HANDLE_VALUE) {
        SetFilePointer(hFile, 0, 0, FILE_END);
        WriteFile(hFile, pcText, strlen(pcText), &dwWritten, 0);
        CloseHandle(hFile);
    }
}

// The normal cursor's node, 0 before the cursors are loaded.
static inline NiNode* GetNormalCursor() {
    return g_pWorldController->m_pMouseController->GetCursor(0);
}

static inline bool IsBackgroundThread() {
    DWORD dwID = g_pDataHandler->m_iBackgroundThreadID;
    return GetCurrentThreadId() == dwID;
}

// True while a movie or a splash screen covers the game.
static inline bool IsLoadScreenShown() {
    return g_pGame && g_pGame->GetLoadScreenManager() &&
           (g_pGame->GetLoadScreenManager()->IsMoviePlaying() || g_pGame->GetLoadScreenManager()->IsSplashShown());
}

// Turns menu mode on. Twice, as a request only counts in the next update.
static inline void ForceMenuModeOn() {
    g_pWorldController->m_bFlagEventMenuModeOff = false;
    UI_RequestMenuModeOn(0);
    UI_UpdateMenuMode();
    UI_RequestMenuModeOn(0);
    UI_UpdateMenuMode();
}

// Reads the input and hands on one of the window's messages.
static inline void PumpInput() {
    MSG kMessage;
    g_pWorldController->UpdateDeltaTime();
    if (g_pWorldController->m_pInputController) g_pWorldController->m_pInputController->ReadState();
    if (PeekMessageA(&kMessage, 0, 0, 0, PM_REMOVE)) {
        TranslateMessage(&kMessage);
        DispatchMessageA(&kMessage);
    }
}

// Reports an error that the game cannot go on from: saves the game if it can,
// shows the message and ends the program.
void ReportError(const char* pcFormat, ...) {   // 0x00476e20
    char acText[1300];
    va_list pArguments;
    va_start(pArguments, pcFormat);
    vsprintf(acText, pcFormat, pArguments);
    AppendToWarningsFile(acText);

    if (g_pDataHandler && g_pWorldController && g_pDataHandler->m_pNonDynamicData && g_pWorldController->m_pGvarCharGenState &&
        g_pWorldController->m_pGvarCharGenState->GetFloatValue() == -1.0f && !g_pDataHandler->m_pNonDynamicData->m_bIsModifyingMasters &&
        !g_pDataHandler->m_pNonDynamicData->m_bIsSavingOrLoading && g_pDataHandler->GetCurrentCell()) {
        if (!g_bErrorSaveNameRead) {
            GetPrivateProfileStringA("SaveNames", "restore", "Restore", g_acErrorSaveName, sizeof(g_acErrorSaveName), ".\\Morrowind.ini");
            g_bErrorSaveNameRead = true;
        }
        g_pDataHandler->m_pNonDynamicData->SaveGame(g_acErrorSaveName, g_acErrorSaveName);
    }

    if (g_pDataHandler && g_pWorldController && g_pWorldController->m_pRenderer && g_pWorldController->m_pMenuController &&
        g_pWorldController->m_apFonts[0] && GetNormalCursor() &&
        (!g_pWorldController->m_pGvarCharGenState || g_pWorldController->m_pGvarCharGenState->m_fValue != 0.0f) &&
        !IsBackgroundThread()) {
        unsigned int uiBackgroundMouse = g_pWorldController->m_pInputController->IsBackgroundMouseOn();
        bool bCharGenStateChanged = false;
        float fCharGenState = 0.0f;
        if (IsLoadScreenShown() && g_pWorldController && g_pWorldController->m_pGvarCharGenState) {
            bCharGenStateChanged = true;
            fCharGenState = g_pWorldController->m_pGvarCharGenState->m_fValue;
            g_pWorldController->m_pGvarCharGenState->m_fValue = 0.0f;
        }
        if (!uiBackgroundMouse) g_pWorldController->m_pInputController->SetBackgroundMouse(true);
        if (!NODE_TRANSFORM(g_pWorldController->m_pMouseController->GetCursorRoot())->m_pParent) {
            g_pWorldController->m_kMenuCamera.m_spCameraRoot->AttachChild(g_pWorldController->m_pMouseController->GetCursorRoot(), false);
            g_pWorldController->m_pMouseController->GetCursorRoot()->UpdateProperties();
            g_pWorldController->m_pMouseController->GetCursorRoot()->UpdateEffects();
        }

        MessageBeep(MB_ICONASTERISK);
        UI_ShowQuestionBox(acText, "OK", 0);
        bool bMenuModeOnEvent = g_pWorldController->m_bFlagEventMenuModeOn;
        bool bMenuModeOffEvent = g_pWorldController->m_bFlagEventMenuModeOff;
        bool bMenuMode = g_pWorldController->m_bFlagMenuMode;
        if (!bMenuMode) ForceMenuModeOn();
        g_pWorldController->m_pMouseController->DropCarried();
        g_pWorldController->m_pMouseController->SetCursor(0, 0);
        g_pWorldController->m_pMenuController->m_pMenuInputController->Update(true);
        Element* pMessage = UI_FindMenu(g_idMenuMessage);
        pMessage->MoveToParent(pMessage->m_pParent, 0);
        while (UI_GetMessageBoxButton() == -1) {
            PumpInput();
            UI_UpdateMenuMode();
            g_pWorldController->m_pMenuController->m_pMenuInputController->Update(true);
            g_pGame->RenderNextFrame(2);
        }
        UI_CloseMessageMenu();
        g_pWorldController->m_bFlagMenuMode = bMenuMode;
        g_pWorldController->m_bFlagEventMenuModeOn = bMenuModeOnEvent;
        g_pWorldController->m_bFlagEventMenuModeOff = bMenuModeOffEvent;
        if (!bMenuMode) UI_RequestMenuModeOff(0);
        if (!uiBackgroundMouse) g_pWorldController->m_pInputController->SetBackgroundMouse(false);
        if (bCharGenStateChanged) g_pWorldController->m_pGvarCharGenState->m_fValue = fCharGenState;
    } else {
        MessageBoxA(0, acText, "Error", MB_SYSTEMMODAL | MB_ICONHAND);
    }
    ExitProcess(0);
}

// Reports a mistake in the data that the game can go on from. The box asks
// whether to; "No" ends the program.
void ReportWarning(const char* pcFormat, ...) {   // 0x00477400
    char acText[1300];
    va_list pArguments;
    va_start(pArguments, pcFormat);
    vsprintf(acText, pcFormat, pArguments);
    char* pcEnd = acText + strlen(acText);
    if (pcEnd[-2] != '\r' || pcEnd[-1] != '\n') strcat(acText, "\r\n");
    AppendToWarningsFile(acText);
    OutputDebugStringA(acText);

    bool bOfferYesToAll = true;
    if (g_pDataHandler && !g_pDataHandler->m_bCellTestRunning &&
        GetPrivateProfileIntA("General", "AllowYesToAll", 0, ".\\Morrowind.ini") != 1) {
        bOfferYesToAll = false;
    }
    bool bGameBox = false;
    if (g_pDataHandler && g_pWorldController && g_pWorldController->m_pRenderer && g_pWorldController->m_pMenuController &&
        g_pWorldController->m_apFonts[0] && g_pWorldController->m_pMouseController->GetCursor(0) &&
        (!g_pWorldController->m_pGvarCharGenState || g_pWorldController->m_pGvarCharGenState->m_fValue != 0.0f)) {
        bGameBox = true;
    }
    LoadMessageTexts();
    strcat(acText, "\r\n");
    if (bOfferYesToAll) {
        if (bGameBox) {
            strcat(acText, g_acWarningText);
        } else {
            strcat(acText, g_acWarningText);
            strcat(acText, " Cancel is \"Yes To All\".");
        }
    } else {
        strcat(acText, g_acWarningText);
    }

    if (!g_bSuppressWarningDialog && !g_bIgnoreAllWarnings) {
        int iAnswer = 0;
        if (bGameBox && !IsBackgroundThread()) {
            unsigned int uiBackgroundMouse = g_pWorldController->m_pInputController->IsBackgroundMouseOn();
            bool bCharGenStateChanged = false;
            float fCharGenState = 0.0f;
            if (IsLoadScreenShown() && g_pWorldController && g_pWorldController->m_pGvarCharGenState) {
                bCharGenStateChanged = true;
                fCharGenState = g_pWorldController->m_pGvarCharGenState->m_fValue;
                g_pWorldController->m_pGvarCharGenState->m_fValue = 0.0f;
            }
            if (!uiBackgroundMouse) g_pWorldController->m_pInputController->SetBackgroundMouse(true);
            if (!NODE_TRANSFORM(g_pWorldController->m_pMouseController->GetCursorRoot())->m_pParent) {
                g_pWorldController->m_kMenuCamera.m_spCameraRoot->AttachChild(g_pWorldController->m_pMouseController->GetCursorRoot(), false);
                g_pWorldController->m_pMouseController->GetCursorRoot()->UpdateProperties();
                g_pWorldController->m_pMouseController->GetCursorRoot()->UpdateEffects();
            }

            MessageBeep(MB_ICONASTERISK);
            if (bOfferYesToAll) {
                UI_ShowQuestionBox(acText, g_acProgramFlowText, g_acProgrammerText, "Yes To All", 0);
            } else {
                UI_ShowQuestionBox(acText, g_acProgramFlowText, g_acProgrammerText, 0);
            }
            bool bMenuModeOnEvent = g_pWorldController->m_bFlagEventMenuModeOn;
            bool bMenuModeOffEvent = g_pWorldController->m_bFlagEventMenuModeOff;
            bool bMenuMode = g_pWorldController->m_bFlagMenuMode;
            if (!bMenuMode) ForceMenuModeOn();
            int iCursor = g_pWorldController->m_pMouseController->m_iCursor;
            g_pWorldController->m_pMouseController->DropCarried();
            g_pWorldController->m_pMouseController->SetCursor(0, 0);
            g_pWorldController->m_pMenuController->m_pMenuInputController->Update(true);
            Element* pMessage = UI_FindMenu(g_idMenuMessage);
            pMessage->MoveToParent(pMessage->m_pParent, 0);
            while (UI_GetMessageBoxButton() == -1) {
                PumpInput();
                g_pWorldController->m_pMenuController->m_pMenuInputController->Update(true);
                UI_UpdateMenuMode();
                g_pGame->RenderNextFrame(2);
            }
            switch (UI_GetMessageBoxButton()) {
            case 0:
                iAnswer = IDYES;
                break;
            case 1:
                iAnswer = IDNO;
                break;
            case 2:
                iAnswer = IDCANCEL;
                break;
            }
            ResetUnknown7B88C0();
            UI_CloseMessageMenu();
            g_pWorldController->m_bFlagMenuMode = bMenuMode;
            g_pWorldController->m_bFlagEventMenuModeOn = bMenuModeOnEvent;
            g_pWorldController->m_bFlagEventMenuModeOff = bMenuModeOffEvent;
            if (!bMenuMode) UI_RequestMenuModeOff(0);
            g_pWorldController->m_pMouseController->SetCursor(iCursor, 0);
            if (!uiBackgroundMouse) g_pWorldController->m_pInputController->SetBackgroundMouse(false);
            if (bCharGenStateChanged) g_pWorldController->m_pGvarCharGenState->m_fValue = fCharGenState;
        } else if (bOfferYesToAll) {
            iAnswer = MessageBoxA(0, acText, "Warning", MB_SYSTEMMODAL | MB_ICONEXCLAMATION | MB_YESNOCANCEL);
        } else {
            iAnswer = MessageBoxA(0, acText, "Warning", MB_SYSTEMMODAL | MB_ICONEXCLAMATION | MB_YESNO);
        }
        if (iAnswer == IDNO) {
            ExitProcess(0);
        } else if (iAnswer == IDCANCEL) {
            g_bIgnoreAllWarnings = true;
        }
    }
}

// Asks a question with "Yes" and "No" in the game's message box. IDYES or IDNO.
// Original bugs: the arguments after the text are not used, and unlike in the
// other two the character generation's state is not put back afterwards.
int AskWarning(const char* pcText, ...) {       // 0x00477b50
    int iAnswer = -1;
    unsigned int uiBackgroundMouse = g_pWorldController->m_pInputController->IsBackgroundMouseOn();
    if (IsLoadScreenShown() && g_pWorldController && g_pWorldController->m_pGvarCharGenState) {
        g_pWorldController->m_pGvarCharGenState->m_fValue = 0.0f;
    }
    if (!uiBackgroundMouse) g_pWorldController->m_pInputController->SetBackgroundMouse(true);
    if (!NODE_TRANSFORM(g_pWorldController->m_pMouseController->GetCursorRoot())->m_pParent) {
        g_pWorldController->m_kMenuCamera.m_spCameraRoot->AttachChild(g_pWorldController->m_pMouseController->GetCursorRoot(), false);
        g_pWorldController->m_pMouseController->GetCursorRoot()->UpdateProperties();
        g_pWorldController->m_pMouseController->GetCursorRoot()->UpdateEffects();
    }
    LoadMessageTexts();
    MessageBeep(MB_ICONASTERISK);
    UI_ShowQuestionBox(pcText, g_acProgramFlowText, g_acProgrammerText, 0);
    ResetUnknown7B88C0();
    bool bMenuModeOnEvent = g_pWorldController->m_bFlagEventMenuModeOn;
    bool bMenuModeOffEvent = g_pWorldController->m_bFlagEventMenuModeOff;
    bool bMenuMode = g_pWorldController->m_bFlagMenuMode;
    if (!bMenuMode) ForceMenuModeOn();
    int iCursor = g_pWorldController->m_pMouseController->m_iCursor;
    g_pWorldController->m_pMouseController->DropCarried();
    g_pWorldController->m_pMouseController->SetCursor(0, 0);
    g_pWorldController->m_pMenuController->m_pMenuInputController->Update(true);
    Element* pMessage = UI_FindMenu(g_idMenuMessage);
    pMessage->MoveToParent(pMessage->m_pParent, 0);
    while (UI_GetMessageBoxButton() == -1) {
        PumpInput();
        UI_UpdateMenuMode();
        g_pWorldController->m_pMenuController->m_pMenuInputController->Update(true);
        g_pGame->RenderNextFrame(2);
    }
    switch (UI_GetMessageBoxButton()) {
    case 0:
        iAnswer = IDYES;
        break;
    case 1:
        iAnswer = IDNO;
        break;
    }
    ResetUnknown7B88C0();
    UI_CloseMessageMenu();
    g_pWorldController->m_bFlagMenuMode = bMenuMode;
    g_pWorldController->m_bFlagEventMenuModeOn = bMenuModeOnEvent;
    g_pWorldController->m_bFlagEventMenuModeOff = bMenuModeOffEvent;
    g_pWorldController->m_pMouseController->SetCursor(iCursor, 0);
    if (!bMenuMode) UI_RequestMenuModeOff(0);
    if (!uiBackgroundMouse) g_pWorldController->m_pInputController->SetBackgroundMouse(false);
    return iAnswer;
}
