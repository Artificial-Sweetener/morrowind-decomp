// MenuInputController: the waiting events.
#include <game/ui.h>

void MenuInputController::SetPendingEvent(int iType, int iData0, int iData1, Element* pSource) {   // 0x0058ee60
    m_akEvents[0].m_iType = iType;
    m_akEvents[0].m_iData0 = iData0;
    m_akEvents[0].m_iData1 = iData1;
    m_akEvents[0].m_pSource = pSource;
    m_akEvents[1].m_iType = 0;
    m_akEvents[1].m_iData0 = 0;
    m_akEvents[1].m_iData1 = 0;
    m_akEvents[1].m_pSource = 0;
}
