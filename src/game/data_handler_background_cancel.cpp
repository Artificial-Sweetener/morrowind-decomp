// DataHandler::CancelBackgroundLoad.
#include <game/data_handler.h>

void DataHandler::CancelBackgroundLoad() {   // 0x0048f900
    m_bBackgroundLoadCancelled = true;
    WaitForBackgroundThread(0, 0);
    g_ucGridEdgesLoading = 0;
    g_cGridEdgesKept = 0;
}
