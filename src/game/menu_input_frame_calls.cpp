// MenuInputController: functions that are called for an element every frame.
#include <game/ui.h>

extern bool g_bInFrameCalls;   // 0x007d207e: working name; set while Update makes the calls

// A second call for the same element and function takes the first one's place.
void MenuInputController::AddFrameCall(FrameCall kCall) {   // 0x0058e560
    kCall.m_cState = FrameCall::STATE_REMOVED;
    RemoveFrameCall(kCall);
    kCall.m_cState = FrameCall::STATE_NEW;
    m_vFrameCalls.push_back(kCall);
}

// While the calls are being made this only marks the entry; Update erases it later.
bool MenuInputController::RemoveFrameCall(FrameCall kCall) {   // 0x0058e7d0
    if (g_bInFrameCalls) {
        for (std::vector<FrameCall>::iterator it = m_vFrameCalls.begin(); it != m_vFrameCalls.end(); it++) {
            if (it->m_pfnHandler == kCall.m_pfnHandler && it->m_pElement == kCall.m_pElement && it->m_cState != FrameCall::STATE_REMOVED) {
                it->m_cState = FrameCall::STATE_REMOVED;
                return true;
            }
        }
        return false;
    }
    for (std::vector<FrameCall>::iterator it = m_vFrameCalls.begin(); it != m_vFrameCalls.end(); it++) {
        if (it->m_pfnHandler == kCall.m_pfnHandler && it->m_pElement == kCall.m_pElement) {
            m_vFrameCalls.erase(it);
            return true;
        }
    }
    return false;
}
