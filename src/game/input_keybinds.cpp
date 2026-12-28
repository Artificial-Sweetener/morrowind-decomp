// InputController::KeybindTest.
#include <game/input_controller.h>

static inline int TestBoth(InputController* pInput, int iAction, int iTransition) {
    if (pInput->TestBinding(pInput->m_akBindings[iAction][0], iTransition) || pInput->TestBinding(pInput->m_akBindings[iAction][1], iTransition)) return 1;
    return 0;
}

int InputController::KeybindTest(int iAction, int iTransition) {
    if (iAction < BINDABLE_ACTION_COUNT) {
        if (m_iGamepadCount) {
            return TestBoth(this, iAction, iTransition);
        }
        return TestBinding(m_akBindings[iAction][0], iTransition);
    }
    switch (iAction) {
    default: return 0;
    case ACTION_SCREENSHOT: return TestKey(DIK_SYSRQ, KEY_DOWN_THIS_FRAME);
    case ACTION_CONSOLE: return TestKey(DIK_GRAVE, KEY_DOWN_THIS_FRAME);
    case ACTION_ESCAPE: return TestKey(DIK_ESCAPE, KEY_DOWN_THIS_FRAME);
    }
}
