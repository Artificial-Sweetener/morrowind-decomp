// TES3::Enchantment: construction and destruction.
#include <windows.h>
#include <game/tes3_file.h>
#include <string.h>
#include <game/magic.h>
#include <game/util.h>
#include <game/book.h>
#include <game/data_handler.h>
#include <game/game_setting.h>
#include <game/object_type.h>

Enchantment::Enchantment() {
    m_pcObjectID = 0;
    char szEmpty[32];
    strcpy(szEmpty, g_szEmptyString);
    TES3_SetStringSlot(&m_pcObjectID, szEmpty);
    memset(&m_ucCastType, 0, 0xCC);   // everything after the id
    m_usFlags |= 1;
    for (int i = 0; i < 8; i++) m_akEffects[i].m_sEffectID = -1;
    m_kObjectType.m_iType = OBJECT_TYPE_ENCHANTMENT;
}

Enchantment::~Enchantment() {
    char szEmpty[32];
    strcpy(szEmpty, g_szEmptyString);
    TES3_SetStringSlot(&m_pcObjectID, szEmpty);
}

// One ENAM per effect; empty slots (-1) are skipped but the scan
// still covers all 8 slots (the original never breaks out early).
bool Enchantment::SaveRecordSpecific(TES3File* pFile) {
    WriteFileHeader(pFile);
    pFile->WriteChunkData('EMAN', GetObjectID(), lstrlenA(GetObjectID()) + 1);
    EnchantmentData kData;
    kData.m_iCastType = (signed char)m_ucCastType;
    kData.m_iMaxCharge = m_usMaxCharge;
    kData.m_iChargeCost = m_usChargeCost;
    kData.m_iFlags = m_usFlags;
    pFile->WriteChunkData('TDNE', &kData, sizeof(kData));
    Effect* pEffect = m_akEffects;
    int i = 8;
    do {
        if (pEffect->m_sEffectID != -1) {
            pFile->WriteChunkData('MANE', pEffect, sizeof(Effect));
        }
        pEffect++;
    } while (--i);
    pFile->EndRecord();
    return true;
}

// With auto-calculation on, the charge holds a number of uses set by the
// cast type.
void Enchantment::CalculateAutoCost(int iUnused) {
    if (m_usFlags & 1) {
        CalculateEffectCost();
        m_usMaxCharge = m_usChargeCost;
        int iUses = 1;
        switch ((signed char)m_ucCastType) {
        case 0:
            iUses = g_pDataHandler->GetGameSetting(GMST_iMagicItemChargeOnce)->m_lValue;
            break;
        case 1:
            iUses = g_pDataHandler->GetGameSetting(GMST_iMagicItemChargeStrike)->m_lValue;
            break;
        case 2:
            iUses = g_pDataHandler->GetGameSetting(GMST_iMagicItemChargeUse)->m_lValue;
            break;
        case 3:
            iUses = g_pDataHandler->GetGameSetting(GMST_iMagicItemChargeConst)->m_lValue;
            break;
        }
        m_usMaxCharge *= iUses;
    }
}

bool Enchantment::CanEnchant(Object* pObject) {
    bool bCanEnchant;
    switch (pObject->m_kObjectType.Get()) {
    case OBJECT_TYPE_BOOK:
        if (static_cast<const Book*>(pObject)->m_iBookType) {
            return m_ucCastType == ENCHANTMENT_CAST_ONCE ? true : false;
        }
        break;
    default:
        break;
    case OBJECT_TYPE_ARMOR:
        switch (m_ucCastType) {
        case ENCHANTMENT_CAST_ONCE:
            goto rejectArmor;
        default:
            if (m_ucCastType != ENCHANTMENT_CAST_ON_STRIKE) goto accepted;
        rejectArmor:
            bCanEnchant = false;
            goto castResult;
        }
    case OBJECT_TYPE_CLOTHING:
        switch (m_ucCastType) {
        case ENCHANTMENT_CAST_ONCE:
            goto rejectClothing;
        default:
            if (m_ucCastType != ENCHANTMENT_CAST_ON_STRIKE) goto accepted;
        rejectClothing:
            bCanEnchant = false;
            goto castResult;
        }
    case OBJECT_TYPE_AMMO:
    case OBJECT_TYPE_WEAPON:
        if (m_ucCastType == ENCHANTMENT_CAST_ONCE) goto rejected;
        if (pObject->IsProjectile() && m_ucCastType != ENCHANTMENT_CAST_ON_STRIKE) goto rejected;
        goto accepted;
    }
    return false;
rejected:
    bCanEnchant = false;
    goto castResult;
accepted:
    bCanEnchant = true;
castResult:
    return bCanEnchant;
}

void Enchantment::Copy(BaseObject* pFrom, int iUnused) {
    *(EnchantmentBlock*)&m_ucCastType = *(EnchantmentBlock*)&((Enchantment*)pFrom)->m_ucCastType;
}
