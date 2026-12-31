// Reading a script's compiled code again from its plugin.
#include <stdlib.h>
#include <string.h>
#include <game/debug.h>
#include <game/script.h>
#include <game/tes3_file.h>

// VC6 keeps the read status and the match flag separate in the subrecord scans.
static inline bool AdvanceScriptSubrecord(TES3File* pFile, const bool& bRead, const bool& bFound) {
    return bRead && !bFound && pFile->HasNextSubrecord();
}

static inline void FindMatchingScriptHeader(Script* pScript, TES3File* pFile, bool& bFound) {
    do {
        unsigned int uiType = pFile->GetNextSubrecord();
        if (uiType == 'DHCS') {
            ScriptHeader kHeader;
            pFile->ReadChunkData(&kHeader, sizeof(kHeader));
            if (_stricmp(kHeader.m_szName, pScript->GetObjectID())) break;
            bFound = true;
        }
        const bool bIsOtherSubrecord = uiType != 'DHCS';
        const bool& bStatus = (bFound ? true : bIsOtherSubrecord) && pFile;
        if (!AdvanceScriptSubrecord(pFile, bStatus, bFound)) break;
    } while (true);
}

static inline void FindScriptBytecode(Script* pScript, TES3File* pFile, bool& bFound) {
    bool bAdvance;
    do {
        unsigned int uiType = pFile->GetNextSubrecord();
        if (uiType == 'TDCS') {
            unsigned int uiSize = pFile->GetChunkSize();
            if (pScript->m_pucMachineCode) free(pScript->m_pucMachineCode);
            pScript->m_pucMachineCode = (unsigned char*)calloc(1, uiSize);
            pFile->ReadChunkData(pScript->m_pucMachineCode, 0);
            bFound = true;
        }
        const bool bIsOtherSubrecord = uiType != 'TDCS';
        const bool& bStatus = (bFound ? true : bIsOtherSubrecord) && pFile;
        if (bStatus && !bFound) {
            bAdvance = pFile->HasNextSubrecord();
        } else {
            break;
        }
    } while (bAdvance);
}

bool Script::ReloadMachineCode() {
    if (!m_pucMachineCode) return true;
    TES3File* pFile = GetSourceMod();
    if (!pFile || !pFile->Reopen(0, false)) return false;
    bool bFound = false;
    do {
        if (pFile->GetFirstSubrecord() == 'TPCS') {
            FindMatchingScriptHeader(this, pFile, bFound);
        }
        if (bFound) break;
    } while (pFile->NextRecord(true));
    if (bFound) {
        bool bLoaded = false;
        FindScriptBytecode(this, pFile, bLoaded);
        if (!bLoaded) {
            ReportWarning("Unable to reload compiled data for script '%s'.\r\n", m_kHeader.m_szName);
            return false;
        }
        ResetEventsAndVars();
        bFound = bLoaded;
    }
    return bFound;
}
