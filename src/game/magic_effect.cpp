// TES3::MagicEffect: construction, destruction and the effect's sounds.
#include <stdlib.h>
#include <string.h>
#include <game/data_handler.h>
#include <game/magic_effect.h>
#include <game/string_buffer.h>

void MagicEffect::ClearData() {
    memset(m_szIcon, 0, sizeof(m_szIcon));
    memset(m_szParticleTexture, 0, sizeof(m_szParticleTexture));
    memset(m_szBoltSound, 0, sizeof(m_szBoltSound));
    memset(m_szHitSound, 0, sizeof(m_szHitSound));
    memset(m_szAreaSound, 0, sizeof(m_szAreaSound));
    memset(m_szCastSound, 0, sizeof(m_szCastSound));
    bool bSharedStrings = (m_uiObjectFlags >> 3) & 1;
    if (!bSharedStrings) {
        if (m_pcCastEffect) free(m_pcCastEffect);
        if (m_pcBoltEffect) free(m_pcBoltEffect);
        if (m_pcHitEffect) free(m_pcHitEffect);
        if (m_pcAreaEffect) free(m_pcAreaEffect);
    }
    m_pcCastEffect = 0;
    m_pcBoltEffect = 0;
    m_pcHitEffect = 0;
    m_pcAreaEffect = 0;
    memset(&m_iSchool, 0, MAGIC_EFFECT_DATA_SIZE);
    m_fSpeed = 1.0f;
    m_fSize = 1.0f;
    m_iID = -1;
    if (m_pcDescription) free(m_pcDescription);
    m_pcDescription = 0;
    m_iDescriptionFileOffset = 0;
    m_kObjectType.m_iType = 0x4645474D;   // 'MGEF'
    SetObjectModified(false);
    SetFlag01(false);
    SetSourceMod(0);
    SetDeleted(true);
    SetSharedStrings(true);
}

MagicEffect::MagicEffect() {
    m_pcDescription = 0;
    m_pcCastEffect = 0;
    m_pcBoltEffect = 0;
    m_pcHitEffect = 0;
    m_pcAreaEffect = 0;
    ClearData();
}

MagicEffect::~MagicEffect() {
    if (m_pcDescription) free(m_pcDescription);
    bool bShared = (m_uiObjectFlags >> 3) & 1;
    if (!bShared) {
        if (m_pcCastEffect) free(m_pcCastEffect);
        if (m_pcBoltEffect) free(m_pcBoltEffect);
        if (m_pcHitEffect) free(m_pcHitEffect);
        if (m_pcAreaEffect) free(m_pcAreaEffect);
    }
}

// The school's failure sound, else the general one.
Sound* MagicEffect::GetSpellFailureSound() {   // 0x004a9f00
    Sound* pDefault = g_pDataHandler->GetNonDynamicData()->FindSound("Spell Failure");
    Sound* pSound = 0;
    switch (m_iSchool) {
    case 0: pSound = g_pDataHandler->GetNonDynamicData()->FindSound("Spell Failure Alteration"); break;
    case 1: pSound = g_pDataHandler->GetNonDynamicData()->FindSound("Spell Failure Conjuration"); break;
    case 2: pSound = g_pDataHandler->GetNonDynamicData()->FindSound("Spell Failure Destruction"); break;
    case 3: pSound = g_pDataHandler->GetNonDynamicData()->FindSound("Spell Failure Illusion"); break;
    case 4: pSound = g_pDataHandler->GetNonDynamicData()->FindSound("Spell Failure Mysticism"); break;
    case 5: pSound = g_pDataHandler->GetNonDynamicData()->FindSound("Spell Failure Restoration"); break;
    }
    if (!pSound) pSound = pDefault;
    return pSound;
}

const char* MagicEffect::GetCastSoundID() {
    if (m_szCastSound[0]) return m_szCastSound;
    return g_apcMagicSchoolSounds[m_iSchool][0];
}

const char* MagicEffect::GetBoltSoundID() {
    if (m_szBoltSound[0]) return m_szBoltSound;
    return g_apcMagicSchoolSounds[m_iSchool][1];
}

const char* MagicEffect::GetHitSoundID() {
    if (m_szHitSound[0]) return m_szHitSound;
    return g_apcMagicSchoolSounds[m_iSchool][2];
}

const char* MagicEffect::GetAreaSoundID() {
    if (m_szAreaSound[0]) return m_szAreaSound;
    return g_apcMagicSchoolSounds[m_iSchool][3];
}

// GetDescription, which lives in another file, where the original has it inlined.
static inline const char* ReadyDescription(MagicEffect* pEffect) {
    if (!g_pDataHandler->GetNonDynamicData()->m_bIsModifyingMasters) pEffect->ReadDescription();
    return pEffect->m_pcDescription;
}

// Keeps a copy; no description for an empty one.
static inline void SetDescription(MagicEffect* pEffect, const char* pcDescription) {
    if (pEffect->m_pcDescription) free(pEffect->m_pcDescription);
    pEffect->m_pcDescription = 0;
    if (pcDescription) {
        unsigned int uiLength = strlen(pcDescription);
        if (uiLength) {
            pEffect->m_pcDescription = (char*)calloc(1, uiLength + 1);
            strcpy(pEffect->m_pcDescription, pcDescription);
        }
    }
}

// Takes over what a file just loaded says about an effect.
void MagicEffect::CopyFromLoading(MagicEffect* pFrom) {   // 0x004a9990
    char* pcID = g_kThreadSafeStringBuffer.Get();
    memcpy(&m_iSchool, &pFrom->m_iSchool, MAGIC_EFFECT_DATA_SIZE);
    strcpy(m_szIcon, pFrom->m_szIcon);
    strcpy(m_szParticleTexture, pFrom->m_szParticleTexture);
    strcpy(m_szBoltSound, pFrom->GetBoltSoundID());
    strcpy(m_szCastSound, pFrom->GetCastSoundID());
    strcpy(m_szHitSound, pFrom->GetHitSoundID());
    strcpy(m_szAreaSound, pFrom->GetAreaSoundID());
    SetDescription(this, ReadyDescription(pFrom));
    if (!GetSharedStrings()) {
        if (m_pcCastEffect) free(m_pcCastEffect);
        if (m_pcBoltEffect) free(m_pcBoltEffect);
        if (m_pcHitEffect) free(m_pcHitEffect);
        if (m_pcAreaEffect) free(m_pcAreaEffect);
    }
    if (!pFrom->GetSharedStrings()) {
        if (pFrom->m_pcCastEffect) {
            strcpy(pcID, pFrom->m_pcCastEffect);
            m_pcCastEffect = (char*)malloc(strlen(pcID) + 1);
            strcpy(m_pcCastEffect, pcID);
        } else m_pcCastEffect = 0;
        if (pFrom->m_pcBoltEffect) {
            strcpy(pcID, pFrom->m_pcBoltEffect);
            m_pcBoltEffect = (char*)malloc(strlen(pcID) + 1);
            strcpy(m_pcBoltEffect, pcID);
        } else m_pcBoltEffect = 0;
        if (pFrom->m_pcHitEffect) {
            strcpy(pcID, pFrom->m_pcHitEffect);
            m_pcHitEffect = (char*)malloc(strlen(pcID) + 1);
            strcpy(m_pcHitEffect, pcID);
        } else m_pcHitEffect = 0;
        if (pFrom->m_pcAreaEffect) {
            strcpy(pcID, pFrom->m_pcAreaEffect);
            m_pcAreaEffect = (char*)malloc(strlen(pcID) + 1);
            strcpy(m_pcAreaEffect, pcID);
        } else m_pcAreaEffect = 0;
    } else {
        m_pcCastEffect = pFrom->m_pcCastEffect;
        m_pcBoltEffect = pFrom->m_pcBoltEffect;
        m_pcHitEffect = pFrom->m_pcHitEffect;
        m_pcAreaEffect = pFrom->m_pcAreaEffect;
    }
    SetSourceMod(pFrom->GetSourceMod());
    m_iDescriptionFileOffset = pFrom->m_iDescriptionFileOffset;
    SetSharedStrings(pFrom->GetSharedStrings());
}
