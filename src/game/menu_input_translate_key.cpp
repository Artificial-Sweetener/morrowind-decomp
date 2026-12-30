// MenuInputController: what a key press means to a text input.
#include <game/direct_input.h>
#include <game/input_controller.h>
#include <game/ui.h>
#include <game/world_controller.h>

// Returns a character, one of the TEXT_KEY_* codes or 0 for a key that means nothing.
int MenuInputController::TranslateKey(int iPressed, unsigned long dwKey) {   // 0x0058f570
    int iKey = 0;
    if (iPressed == 2) {
        if (dwKey == DIK_LSHIFT || dwKey == DIK_RSHIFT) {
            m_iModifierKeys &= (unsigned short)~MODIFIER_SHIFT;
            m_bShiftKeyDown = false;
        } else if (dwKey == DIK_LMENU || dwKey == DIK_RMENU) {
            m_iModifierKeys &= (unsigned short)~MODIFIER_ALT;
        } else if (dwKey == DIK_LCONTROL || dwKey == DIK_RCONTROL) {
            m_iModifierKeys &= (unsigned short)~MODIFIER_CONTROL;
        }
        m_iRepeatKeyCode = 0;
    } else if (iPressed == 1) {
        int iCharacter = g_pWorldController->m_pInputController->TranslateScanCode(dwKey, m_bShiftKeyDown);
        if (iCharacter == 27) {
            iKey = 0;
        } else if (iCharacter == '\b') {
            iKey = TEXT_KEY_BACKSPACE;
            m_iRepeatKeyCode = iKey;
        } else if (iCharacter == '|') {   // would end a text in the menus' markup
            iKey = 0;
        } else if (iCharacter == '\r') {
            iKey = TEXT_KEY_ENTER;
        } else if (dwKey == DIK_LSHIFT || dwKey == DIK_RSHIFT) {
            m_iModifierKeys |= MODIFIER_SHIFT;
            m_bShiftKeyDown = true;
        } else if (dwKey == DIK_LMENU || dwKey == DIK_RMENU) {
            m_iModifierKeys |= MODIFIER_ALT;
        } else if (dwKey == DIK_LCONTROL || dwKey == DIK_RCONTROL) {
            m_iModifierKeys |= MODIFIER_CONTROL;
        } else if (dwKey == DIK_LEFT) {
            iKey = TEXT_KEY_LEFT;
            m_iRepeatKeyCode = iKey;
        } else if (dwKey == DIK_RIGHT) {
            iKey = TEXT_KEY_RIGHT;
            m_iRepeatKeyCode = iKey;
        } else if (dwKey == DIK_UP) {
            iKey = TEXT_KEY_UP;
        } else if (dwKey == DIK_DOWN) {
            iKey = TEXT_KEY_DOWN;
        } else if (dwKey == DIK_HOME) {
            iKey = TEXT_KEY_HOME;
        } else if (dwKey == DIK_END) {
            iKey = TEXT_KEY_END;
        } else if (dwKey == DIK_DELETE) {
            iKey = TEXT_KEY_DELETE;
            m_iRepeatKeyCode = iKey;
        } else {
            m_iRepeatKeyCode = iCharacter;
            iKey = iCharacter;
        }
    }
    return iKey;
}
