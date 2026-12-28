// MagicInstanceController: the casts' own updates, and ending all of them.
#include <game/magic_instance.h>
#include <game/global_variable.h>
#include <game/mobile.h>
#include <game/spell_effects.h>
#include <game/world_controller.h>

const float SECONDS_PER_HOUR = 3600.0f;

void MagicInstanceController::ProcessHour() {   // 0x00455240
    if (!m_bFlagNoProcess) {
        InterruptCasting(g_pWorldController->GetMobilePlayer()->m_pReference);
        float fTimescale = g_pWorldController->m_pGvarTimescale->m_fValue;
        ProcessInstances(SECONDS_PER_HOUR / fTimescale);
    }
}

// NOT MATCHING YET (0x00455290): exact with Visual C++ 6 Service Pack 5's compiler; the release
// one loads the end of the map into a register for the comparison.
void MagicInstanceController::ProcessInstances(float fDeltaTime) {   // 0x00455290
    if (m_bFlagNoProcess) return;
    SerialMap::iterator it;
    for (it = m_mapSerialToInstance.begin(); it != m_mapSerialToInstance.end(); ++it) it->second->Process(fDeltaTime);
    for (it = m_mapSerialToInstance.begin(); it != m_mapSerialToInstance.end(); ++it) {
        SerialMap::iterator itRetired = it;
        if (itRetired->second->m_kStateBlock.m_iState == MAGIC_EFFECT_STATE_RETIRED) {
            ++it;
            RetireMagicBySerial(itRetired->first);
            if (m_mapSerialToInstance.size() <= 1) return;
            --it;
        }
    }
}

void MagicInstanceController::RetireAll() {   // 0x00455a80
    for (SerialMap::iterator it = m_mapSerialToInstance.begin(); it != m_mapSerialToInstance.end(); ++it) {
        MagicSourceInstance* pSource = it->second;
        pSource->Retire();
        pSource->m_kStateBlock.m_iState = MAGIC_EFFECT_STATE_ENDING;
    }
    bool bFlagNoProcess = m_bFlagNoProcess;
    m_bFlagNoProcess = false;
    ProcessInstances(0.0f);
    m_bFlagNoProcess = bFlagNoProcess;
}
