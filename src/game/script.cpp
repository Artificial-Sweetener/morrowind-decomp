// TES3::Script: construction, and reading local variables, from the
// script's own values or from those of the reference running it.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/game.h>
#include <game/iterated_list.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/script.h>
#include <game/string_buffer.h>
#include <game/world_controller.h>

InfixToPostfix::InfixToPostfix() {
    m_iUnknown444 = -1;
    m_iUnknown648 = -1;
    m_iError = 0;
}

Script::Script() {
    memset(&m_kHeader, 0, sizeof(m_kHeader));
    memset(g_aiScriptIfFlags, 0, sizeof(g_aiScriptIfFlags));
    memset(g_aiScriptWhileFlags, 0, sizeof(g_aiScriptWhileFlags));
    m_ppcShortVarNames = 0;
    m_ppcLongVarNames = 0;
    m_ppcFloatVarNames = 0;
    m_pcVarNames = 0;
    m_pucMachineCode = 0;
    m_pUnknown54 = 0;
    g_pScriptLocalVariables = 0;
    g_iScriptIfDepth = 0;
    g_iScriptWhileDepth = 0;
    g_bScriptFromConsole = 0;
    g_pScriptShownGlobal = 0;
    g_iScriptSkipCount = 0;
    g_iScriptOpCode = 0xFFFF;
    m_kObjectType.m_iType = 0x54504353;   // SCPT
}

short Script::GetShortValue(unsigned int uiIndex, bool bUseLocalVars) {
    if (uiIndex >= m_kHeader.m_uiShortCount) {
        ReportWarning("Trying to access short %d in script %s when there are only %d local shorts.\r\n", uiIndex, m_kHeader.m_szName, m_kHeader.m_uiShortCount);
    }
    if (bUseLocalVars && g_pScriptLocalVariables) return g_pScriptLocalVariables->m_psShortValues[uiIndex];
    return m_kVarValues.m_psShortValues[uiIndex];
}

long Script::GetLongValue(unsigned int uiIndex, bool bUseLocalVars) {
    if (uiIndex >= m_kHeader.m_uiLongCount) {
        ReportWarning("Trying to access long %d in script %s when there are only %d local longs.\r\n", uiIndex, m_kHeader.m_szName, m_kHeader.m_uiLongCount);
    }
    if (bUseLocalVars && g_pScriptLocalVariables) return g_pScriptLocalVariables->m_plLongValues[uiIndex];
    return m_kVarValues.m_plLongValues[uiIndex];
}

float Script::GetFloatValue(unsigned int uiIndex, bool bUseLocalVars) {
    if (uiIndex >= m_kHeader.m_uiFloatCount) {
        ReportWarning("Trying to access float %d in script %s when there are only %d local floats.\r\n", uiIndex, m_kHeader.m_szName, m_kHeader.m_uiFloatCount);
    }
    if (bUseLocalVars && g_pScriptLocalVariables) return g_pScriptLocalVariables->m_pfFloatValues[uiIndex];
    return m_kVarValues.m_pfFloatValues[uiIndex];
}

// Takes copies of the compiled machine code and variable names.
void Script::SetToCompiledResult(ScriptHeader* pHeader, void* pMachineCode, const char* pcVarNames, bool bUnknown) {
    m_kHeader = *pHeader;
    free(m_pcVarNames);
    m_pcVarNames = 0;
    if (m_kHeader.m_uiLocalVarNameSize) {
        m_pcVarNames = (char*)calloc(1, m_kHeader.m_uiLocalVarNameSize);
        memcpy(m_pcVarNames, pcVarNames, m_kHeader.m_uiLocalVarNameSize);
    }
    free(m_pucMachineCode);
    m_pucMachineCode = 0;
    if (m_kHeader.m_uiDataSize) {
        m_pucMachineCode = (unsigned char*)calloc(1, m_kHeader.m_uiDataSize);
        memcpy(m_pucMachineCode, pMachineCode, m_kHeader.m_uiDataSize);
    }
    ResetEventsAndVars();
    if (bUnknown) ResolveReferences();
}

ScriptVariables::ScriptVariables() {
    memset(this, 0, sizeof(*this));
}

ScriptVariables::~ScriptVariables() {
    if (m_pHitWeapons) {
        while (m_pHitWeapons->m_uiCount) {
            WeaponHitFlags* pFlags = (WeaponHitFlags*)m_pHitWeapons->GetFirst()->m_pData;
            m_pHitWeapons->RemoveData(pFlags);
            delete pFlags;
        }
        delete m_pHitWeapons;
        m_pHitWeapons = 0;
    }
    free(m_psShortValues);
    free(m_plLongValues);
    free(m_pfFloatValues);
}

Script::~Script() {
    free(m_ppcShortVarNames);
    free(m_ppcLongVarNames);
    free(m_ppcFloatVarNames);
    free(m_pcVarNames);
    free(m_pucMachineCode);
    free(m_pUnknown54);
}

ScriptVariables* Script::FUN_004ff600() {
    if (!m_kHeader.m_uiShortCount && !m_kHeader.m_uiLongCount && !m_kHeader.m_uiFloatCount
        && (!m_kVarValues.m_pHitWeapons || !m_kVarValues.m_pHitWeapons->m_uiCount)) {
        return 0;
    }
    ScriptVariables* pVariables = new ScriptVariables;
    if (m_kHeader.m_uiShortCount) {
        unsigned int uiSize = m_kHeader.m_uiShortCount * sizeof(short);
        pVariables->m_psShortValues = (short*)malloc(uiSize);
        memcpy(pVariables->m_psShortValues, m_kVarValues.m_psShortValues, uiSize);
    }
    if (m_kHeader.m_uiLongCount) {
        unsigned int uiSize = m_kHeader.m_uiLongCount * sizeof(long);
        pVariables->m_plLongValues = (long*)malloc(uiSize);
        memcpy(pVariables->m_plLongValues, m_kVarValues.m_plLongValues, uiSize);
    }
    if (m_kHeader.m_uiFloatCount) {
        unsigned int uiSize = m_kHeader.m_uiFloatCount * sizeof(float);
        pVariables->m_pfFloatValues = (float*)malloc(uiSize);
        memcpy(pVariables->m_pfFloatValues, m_kVarValues.m_pfFloatValues, uiSize);
    }
    if (m_kVarValues.m_pHitWeapons) pVariables->CopyHitFlags(&m_kVarValues);
    return pVariables;
}
