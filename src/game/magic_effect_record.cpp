// TES3::MagicEffect: its MGEF record, and what is looked up after loading.
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/game_setting.h>
#include <game/magic_effect.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/ui.h>

// The id of a visual effect ResolveLinks has found.
static inline const char* GetEffectObjectID(char* pcEffect) { return ((PhysicalObject*)pcEffect)->GetObjectID(); }

// Texts and sounds that are the default ones are left out.
bool MagicEffect::SaveRecordSpecific(TES3File* pFile) {   // 0x004a8ef0
    char* pcID = g_kThreadSafeStringBuffer.Get();
    WriteFileHeader(pFile);
    pFile->WriteChunkData('XDNI', &m_iID, sizeof(m_iID));
    pFile->WriteChunkData('TDEM', &m_iSchool, MAGIC_EFFECT_DATA_SIZE);
    if (strlen(m_szIcon)) pFile->WriteChunkData('XETI', m_szIcon, lstrlenA(m_szIcon) + 1);
    if (strlen(m_szParticleTexture) && stricmp(m_szParticleTexture, "Tx_Default.tga")) {
        pFile->WriteChunkData('XETP', m_szParticleTexture, lstrlenA(m_szParticleTexture) + 1);
    }
    if (m_szBoltSound[0] && stricmp(m_szBoltSound, g_apcMagicSchoolSounds[m_iSchool][1])) {
        pFile->WriteChunkData('DNSB', m_szBoltSound, lstrlenA(m_szBoltSound) + 1);
    }
    if (m_szCastSound[0] && stricmp(m_szCastSound, g_apcMagicSchoolSounds[m_iSchool][0])) {
        pFile->WriteChunkData('DNSC', m_szCastSound, lstrlenA(m_szCastSound) + 1);
    }
    if (m_szHitSound[0] && stricmp(m_szHitSound, g_apcMagicSchoolSounds[m_iSchool][2])) {
        pFile->WriteChunkData('DNSH', m_szHitSound, lstrlenA(m_szHitSound) + 1);
    }
    if (m_szAreaSound[0] && stricmp(m_szAreaSound, g_apcMagicSchoolSounds[m_iSchool][3])) {
        pFile->WriteChunkData('DNSA', m_szAreaSound, lstrlenA(m_szAreaSound) + 1);
    }
    if (m_pcCastEffect) {
        strcpy(pcID, GetEffectObjectID(m_pcCastEffect));
        if (stricmp(pcID, "VFX_DefaultCast")) pFile->WriteChunkData('XFVC', pcID, lstrlenA(pcID) + 1);
    }
    if (m_pcBoltEffect) {
        strcpy(pcID, GetEffectObjectID(m_pcBoltEffect));
        if (stricmp(pcID, "VFX_DefaultBolt")) pFile->WriteChunkData('XFVB', pcID, lstrlenA(pcID) + 1);
    }
    if (m_pcHitEffect) {
        strcpy(pcID, GetEffectObjectID(m_pcHitEffect));
        if (stricmp(pcID, "VFX_DefaultHit")) pFile->WriteChunkData('XFVH', pcID, lstrlenA(pcID) + 1);
    }
    if (m_pcAreaEffect) {
        strcpy(pcID, GetEffectObjectID(m_pcAreaEffect));
        if (stricmp(pcID, "VFX_DefaultArea")) pFile->WriteChunkData('XFVA', pcID, lstrlenA(pcID) + 1);
    }
    if (m_pcDescription) pFile->WriteChunkData('CSED', m_pcDescription, strlen(m_pcDescription));
    pFile->EndRecord();
    return true;
}

static inline const char* GetEffectName(int iEffectID) {
    return g_pDataHandler->GetGameSetting(g_aiMagicEffectNameSettings[iEffectID])->m_pcValue;
}

void MagicEffect::ResolveLinks(NonDynamicData* pData) {   // 0x004a9240
    if (GetSharedStrings()) return;
    char* pcID = g_kThreadSafeStringBuffer.Get();
    if (m_pcCastEffect) {
        strcpy(pcID, m_pcCastEffect);
        free(m_pcCastEffect);
        m_pcCastEffect = (char*)pData->ResolveObject(pcID);
        if (!m_pcCastEffect) ReportWarning("Could not locate cast VFX object '%s' for magic effect '%s'.", pcID, g_pDataHandler->GetGameSetting(g_aiMagicEffectNameSettings[m_iID])->m_pcValue);
    }
    if (!m_pcCastEffect) m_pcCastEffect = (char*)pData->ResolveObject("VFX_DefaultCast");
    if (m_pcBoltEffect) {
        strcpy(pcID, m_pcBoltEffect);
        free(m_pcBoltEffect);
        m_pcBoltEffect = (char*)pData->ResolveObject(pcID);
        if (!m_pcBoltEffect) ReportWarning("Could not locate bolt VFX object '%s' for magic effect '%s'.", pcID, g_pDataHandler->GetGameSetting(g_aiMagicEffectNameSettings[m_iID])->m_pcValue);
    }
    if (!m_pcBoltEffect) m_pcBoltEffect = (char*)pData->ResolveObject("VFX_DefaultBolt");
    if (m_pcHitEffect) {
        strcpy(pcID, m_pcHitEffect);
        free(m_pcHitEffect);
        m_pcHitEffect = (char*)pData->ResolveObject(pcID);
        if (!m_pcHitEffect) ReportWarning("Could not locate hit VFX object '%s' for magic effect '%s'.", pcID, g_pDataHandler->GetGameSetting(g_aiMagicEffectNameSettings[m_iID])->m_pcValue);
    }
    if (!m_pcHitEffect) m_pcHitEffect = (char*)pData->ResolveObject("VFX_DefaultHit");
    if (m_pcAreaEffect) {
        strcpy(pcID, m_pcAreaEffect);
        free(m_pcAreaEffect);
        m_pcAreaEffect = (char*)pData->ResolveObject(pcID);
        if (!m_pcAreaEffect) ReportWarning("Could not locate area VFX object '%s' for magic effect '%s'.", pcID, g_pDataHandler->GetGameSetting(g_aiMagicEffectNameSettings[m_iID])->m_pcValue);
    }
    if (!m_pcAreaEffect) m_pcAreaEffect = (char*)pData->ResolveObject("VFX_DefaultArea");
    SetSharedStrings(true);
}

bool MagicEffect::LoadObjectSpecific(TES3File* pFile) {   // 0x004a9520
    if (pFile->GetFirstSubrecord() != 'FEGM') return false;
    m_uiObjectFlags = pFile->m_kCurrentFormHeader.m_uiFlags;
    SetSharedStrings(false);
    int iTag = pFile->GetNextSubrecord();
    while (iTag) {
        switch (iTag) {
        case 'TDEM':
            pFile->ReadChunkData(&m_iSchool, MAGIC_EFFECT_DATA_SIZE);
            break;
        case 'XETI':
            pFile->ReadChunkData(m_szIcon, sizeof(m_szIcon));
            break;
        case 'XETP':
            pFile->ReadChunkData(m_szParticleTexture, sizeof(m_szParticleTexture));
            break;
        case 'DNSB':
            pFile->ReadChunkData(m_szBoltSound, sizeof(m_szBoltSound));
            break;
        case 'DNSC':
            pFile->ReadChunkData(m_szCastSound, sizeof(m_szCastSound));
            break;
        case 'DNSH':
            pFile->ReadChunkData(m_szHitSound, sizeof(m_szHitSound));
            break;
        case 'DNSA':
            pFile->ReadChunkData(m_szAreaSound, sizeof(m_szAreaSound));
            break;
        case 'XFVC': {
            unsigned int uiSize = pFile->m_kCurrentChunkHeader.m_uiSize;
            if (uiSize) {
                if (m_pcCastEffect) free(m_pcCastEffect);
                m_pcCastEffect = (char*)malloc(uiSize);
                pFile->ReadChunkData(m_pcCastEffect, uiSize);
            }
            break;
        }
        case 'XFVB': {
            unsigned int uiSize = pFile->m_kCurrentChunkHeader.m_uiSize;
            if (uiSize) {
                if (m_pcBoltEffect) free(m_pcBoltEffect);
                m_pcBoltEffect = (char*)malloc(uiSize);
                pFile->ReadChunkData(m_pcBoltEffect, uiSize);
            }
            break;
        }
        case 'XFVH': {
            unsigned int uiSize = pFile->m_kCurrentChunkHeader.m_uiSize;
            if (uiSize) {
                if (m_pcHitEffect) free(m_pcHitEffect);
                m_pcHitEffect = (char*)malloc(uiSize);
                pFile->ReadChunkData(m_pcHitEffect, uiSize);
            }
            break;
        }
        case 'XFVA': {
            unsigned int uiSize = pFile->m_kCurrentChunkHeader.m_uiSize;
            if (uiSize) {
                if (m_pcAreaEffect) free(m_pcAreaEffect);
                m_pcAreaEffect = (char*)malloc(uiSize);
                pFile->ReadChunkData(m_pcAreaEffect, uiSize);
            }
            break;
        }
        case 'CSED':
            // A description is only read now when a game is being loaded;
            // otherwise ReadDescription gets it when it is first asked for.
            if (m_pcDescription) free(m_pcDescription);
            if (!g_pDataHandler->GetNonDynamicData()->m_bIsSavingOrLoading) {
                m_iDescriptionFileOffset = pFile->m_uiFileOffsetNextForm;
                m_pcDescription = 0;
            } else {
                m_pcDescription = (char*)calloc(1, pFile->GetChunkSize() + 1);
                pFile->ReadChunkData(m_pcDescription, 0);
            }
            break;
        case 'ELED':
            SetDeleted(true);
            break;
        }
        if (!pFile->HasNextSubrecord()) break;
        iTag = pFile->GetNextSubrecord();
    }
    return true;
}

static inline bool SeekTo(TES3File& kFile, unsigned int uiOffset) {
    return kFile.SetFilePointer(uiOffset);
}

void MagicEffect::ReadDescription() {   // 0x004a97a0
    if (m_pcDescription) return;
    TES3File* pSource = GetSourceMod();
    if (!pSource || !m_iDescriptionFileOffset) return;
    TES3File kFile(pSource->m_szPath, pSource->m_szFileName, 0);
    StlList* pFiles = g_pDataHandler->m_pNonDynamicData->m_pGameFiles;
    kFile.CollectActiveMods2(pFiles, false);
    if (!kFile.Reopen(0, false)) return;
    if (!SeekTo(kFile, m_iDescriptionFileOffset)) {
        kFile.Close();
        return;
    }
    if (kFile.GetFirstSubrecord() != 'FEGM') {
        kFile.Close();
        return;
    }
    do {
        if (kFile.GetNextSubrecord() == 'CSED') {
            m_pcDescription = (char*)calloc(1, kFile.m_kCurrentChunkHeader.m_uiSize + 1);
            kFile.ReadChunkData(m_pcDescription, 0);
            kFile.Close();
        }
    } while (!m_pcDescription && kFile.HasNextSubrecord());
}
