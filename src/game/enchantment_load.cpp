// TES3::Enchantment: reading the ENCH record.
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/magic.h>
#include <game/tes3_file.h>

// The 272-byte ENDT of an older layout, effects included.
struct OldEnchantmentData {
    int m_iCastType;
    int m_iChargeCost;
    int m_iMaxCharge;
    OldEffect m_akEffects[8];
    int m_iFlags;
};

// Reads the current layouts and two older ones.
bool Enchantment::LoadObjectSpecific(TES3File* pFile) {   // 0x004aaff0
    if (pFile->GetFirstSubrecord() != 'HCNE') return false;
    m_uiObjectFlags = pFile->m_kCurrentFormHeader.m_uiFlags;
    int iEffect = -1;
    char szID[32];
    int iTag = pFile->GetNextSubrecord();
    while (iTag) {
        switch (iTag) {
        case 'EMAN':
            pFile->ReadChunkData(szID, sizeof(szID));
            SetID(szID);
            break;
        case 'ELED':
            SetDeleted(true);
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
                    ReportWarning("Unrecognized data format for ENAM_ID in enchanting '%s'.", GetObjectID());
                }
                // Even an unrecognized ENAM consumes a slot.
                iEffect++;
            }
            break;
        case 'TDNE':
            if (pFile->m_kCurrentChunkHeader.m_uiSize == 272) {
                OldEnchantmentData kData;
                EnchantmentBlock* pBlock = GetBlock();
                pFile->ReadChunkData(&kData, 272);
                m_ucCastType = kData.m_iCastType;
                m_usChargeCost = kData.m_iChargeCost;
                m_usMaxCharge = kData.m_iMaxCharge;
                for (int i = 0; i < 8; i++) {
                    pBlock->m_akEffects[i].m_sEffectID = kData.m_akEffects[i].m_iEffectID;
                    pBlock->m_akEffects[i].m_cSkillID = kData.m_akEffects[i].m_iSkillID;
                    pBlock->m_akEffects[i].m_cAttributeID = kData.m_akEffects[i].m_iAttributeID;
                    pBlock->m_akEffects[i].m_cRangeType = kData.m_akEffects[i].m_iRangeType;
                    pBlock->m_akEffects[i].m_iRadius = kData.m_akEffects[i].m_iRadius;
                    pBlock->m_akEffects[i].m_iDuration = kData.m_akEffects[i].m_iDuration;
                    pBlock->m_akEffects[i].m_iMagnitudeMin = kData.m_akEffects[i].m_iMagnitudeMin;
                    pBlock->m_akEffects[i].m_iMagnitudeMax = kData.m_akEffects[i].m_iMagnitudeMax;
                }
                m_usFlags = kData.m_iFlags;
            } else if (pFile->m_kCurrentChunkHeader.m_uiSize == sizeof(EnchantmentData)) {
                EnchantmentData kData;
                pFile->ReadChunkData(&kData, pFile->m_kCurrentChunkHeader.m_uiSize);
                m_ucCastType = kData.m_iCastType;
                m_usMaxCharge = kData.m_iMaxCharge;
                m_usChargeCost = kData.m_iChargeCost;
                m_usFlags = kData.m_iFlags;
                iEffect = 0;
            } else if (pFile->m_kCurrentChunkHeader.m_uiSize == sizeof(EnchantmentBlock)) {
                pFile->ReadChunkData(&m_ucCastType, pFile->m_kCurrentChunkHeader.m_uiSize);
            } else {
                ReportWarning("Unrecognized data format in enchanting '%s'.", GetObjectID());
            }
            if (g_pDataHandler->m_pNonDynamicData->m_bIsSavingOrLoading) SetAutoCalc(false);
            break;
        }
        if (!pFile->HasNextSubrecord()) break;
        iTag = pFile->GetNextSubrecord();
    }
    return true;
}
