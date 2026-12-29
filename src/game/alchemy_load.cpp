// TES3::Alchemy: reading the ALCH record.
#include <stdlib.h>
#include <string.h>
#include <game/alchemy.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/tes3_file.h>
#include <game/util.h>

// The 268-byte ALDT of an older layout, effects included.
struct OldAlchemyData {
    float m_fWeight;
    int m_iValue;
    OldEffect m_akEffects[8];
    int m_iFlags;
};

// Reads the current layouts and two older ones.
bool Alchemy::LoadObjectSpecific(TES3File* pFile) {   // 0x004abd90
    if (pFile->GetFirstSubrecord() != 'HCLA') return false;
    m_uiObjectFlags = pFile->m_kCurrentFormHeader.m_uiFlags;
    SetSharedStrings(false);
    int iEffect = -1;
    char szText[32];
    int iTag = pFile->GetNextSubrecord();
    while (iTag) {
        switch (iTag) {
        case 'EMAN':
            pFile->ReadChunkData(szText, sizeof(szText));
            PhysicalObject::SetID(szText);
            break;
        case 'ELED':
            SetDeleted(true);
            break;
        case 'IRCS': {
            // The script stays an id until the records are linked.
            unsigned int uiSize = pFile->m_kCurrentChunkHeader.m_uiSize;
            if (uiSize) {
                if (m_pScript) {
                    free(m_pScript);
                    m_pScript = 0;
                }
                char* pcScriptID = (char*)malloc(uiSize + 1);
                pFile->ReadChunkData(pcScriptID, uiSize);
                pcScriptID[uiSize] = 0;
                m_pScript = (Script*)pcScriptID;
            }
            break;
        }
        case 'LDOM':
            pFile->ReadChunkData(szText, sizeof(szText));
            SetModelPath(szText);
            break;
        case 'MANE':
            if (iEffect >= 0 && iEffect < 8) {
                if (pFile->m_kCurrentChunkHeader.m_uiSize == 32) {
                    OldEffect kOld;
                    pFile->ReadChunkData(&kOld, 32);
                    m_akEffects[iEffect].m_sEffectID = kOld.m_iEffectID;
                    m_akEffects[iEffect].m_cSkillID = kOld.m_iSkillID;
                    m_akEffects[iEffect].m_cAttributeID = kOld.m_iAttributeID;
                    m_akEffects[iEffect].m_cRangeType = kOld.m_iRangeType;
                    m_akEffects[iEffect].m_iRadius = kOld.m_iRadius;
                    m_akEffects[iEffect].m_iDuration = kOld.m_iDuration;
                    // A reference for the magnitude pair keeps both stores on the same base.
                    Effect& kEffect = m_akEffects[iEffect];
                    kEffect.m_iMagnitudeMin = kOld.m_iMagnitudeMin;
                    kEffect.m_iMagnitudeMax = kOld.m_iMagnitudeMax;
                } else if (pFile->m_kCurrentChunkHeader.m_uiSize == sizeof(Effect)) {
                    pFile->ReadChunkData(&m_akEffects[iEffect], pFile->m_kCurrentChunkHeader.m_uiSize);
                } else {
                    ReportWarning("Unrecognized data format for ENAM_ID in alchemy '%s'.", GetObjectID());
                }
                // Even an unrecognized ENAM consumes a slot.
                iEffect++;
            }
            break;
        case 'TXET':
            pFile->ReadChunkData(szText, sizeof(szText));
            TES3_SetStringSlot(&m_pcIcon, szText);
            break;
        case 'TDLA':
            if (pFile->m_kCurrentChunkHeader.m_uiSize == sizeof(OldAlchemyData)) {
                OldAlchemyData kData;
                pFile->ReadChunkData(&kData, sizeof(OldAlchemyData));
                m_fWeight = kData.m_fWeight;
                m_usValue = kData.m_iValue;
                for (int i = 0; i < 8; i++) {
                    memset(&m_akEffects[i], 0, sizeof(Effect));
                    m_akEffects[i].m_iDuration = kData.m_akEffects[i].m_iDuration;
                    m_akEffects[i].m_sEffectID = kData.m_akEffects[i].m_iEffectID;
                    m_akEffects[i].m_iMagnitudeMax = kData.m_akEffects[i].m_iMagnitudeMax;
                    m_akEffects[i].m_iMagnitudeMin = kData.m_akEffects[i].m_iMagnitudeMin;
                }
                m_usFlags = kData.m_iFlags;
            } else if (pFile->m_kCurrentChunkHeader.m_uiSize == sizeof(AlchemyStats) + 4) {
                pFile->ReadChunkData(GetStats(), pFile->m_kCurrentChunkHeader.m_uiSize);
            } else if (pFile->m_kCurrentChunkHeader.m_uiSize == sizeof(AlchemyData)) {
                AlchemyData kData;
                pFile->ReadChunkData(&kData, pFile->m_kCurrentChunkHeader.m_uiSize);
                m_usFlags = kData.m_iFlags;
                m_usValue = kData.m_iValue;
                m_fWeight = kData.m_fWeight;
                iEffect = 0;
            } else {
                ReportWarning("Unrecognized data format in alchemy '%s'.", GetObjectID());
            }
            if (g_pDataHandler->m_pNonDynamicData->m_bIsSavingOrLoading) SetAutoCalc(false);
            break;
        case 'MANF':
            pFile->ReadChunkData(szText, sizeof(szText));
            SetName(szText);
            break;
        }
        if (!pFile->HasNextSubrecord()) break;
        iTag = pFile->GetNextSubrecord();
    }
    return true;
}
