// MagicInstanceController: the SPLM record, the casts in a saved game.
#include <game/magic_instance.h>
#include <game/debug.h>
#include <game/tes3_file.h>

extern unsigned int g_uiLastMagicSerial;   // 0x007cf0fc: the highest serial number given out. Working name

void MagicInstanceController::Save(TES3File* pFile) {   // 0x004544e0
    if (!m_mapSerialToInstance.size()) return;
    BaseObject kHeader;
    kHeader.m_kObjectType.Set('MLPS');
    kHeader.WriteFileHeader(pFile);
    for (SerialMap::iterator it = m_mapSerialToInstance.begin(); it != m_mapSerialToInstance.end(); ++it) {
        it->second->SaveRecordSpecific(pFile);
    }
    pFile->EndRecord();
}

void MagicInstanceController::Load(TES3File* pFile) {   // 0x004545b0
    if (pFile->GetFirstSubrecord() != 'MLPS') return;
    for (unsigned int uiTag = pFile->GetNextSubrecord(); uiTag; uiTag = pFile->GetNextSubrecord()) {
        if (uiTag == 'EMAN') {
            MagicSourceInstance* pSource = new MagicSourceInstance;
            if (pSource->LoadObjectSpecific(pFile)) {
                if (pSource->m_uiSerialNumber > g_uiLastMagicSerial) g_uiLastMagicSerial = pSource->m_uiSerialNumber;
                AddInstance(pSource);
            } else {
                if (pSource->m_acMagicID[0]) ReportWarning("Failed to load spell '%s'.", pSource->m_acMagicID);
                else ReportWarning("Failed to load unknown spell.");
                delete pSource;
            }
        }
        if (!pFile->HasNextSubrecord()) break;
    }
}
