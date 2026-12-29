// MagicInstanceController: taking casts out of the maps.
#include <game/magic_instance.h>
#include <game/data_handler.h>
#include <game/item_data.h>
#include <game/mobile.h>
#include <game/object_type.h>
#include <game/reference.h>

// Takes a cast out of the map of who cast what.
static inline void EraseCaster(MagicInstanceController* pController, const MagicInstanceController::SerialMap::iterator& itCast) {
    MagicInstanceController::CasterMap::iterator it;
    for (it = pController->m_mapReferenceToSerial.begin(); it != pController->m_mapReferenceToSerial.end(); ++it) {
        if (it->second == itCast->first) {
            pController->m_mapReferenceToSerial.erase(it);
            break;
        }
    }
}

// Forgets a cast. What a one-use item or potion was used for goes with it: its
// data, and the object too when no file knows it. The original looks at what find
// gives without checking that there is such a cast.
void MagicInstanceController::RetireMagicBySerial(unsigned int uiSerial) {   // 0x00455070
    SerialMap::iterator it = m_mapSerialToInstance.find(uiSerial);
    if (it->first != uiSerial) return;

    EraseCaster(this, it);
    ItemMap::iterator itItem;
    for (itItem = m_mapItemDataToSerial.begin(); itItem != m_mapItemDataToSerial.end(); ++itItem) {
        if (itItem->second == it->first) {
            m_mapItemDataToSerial.erase(itItem);
            break;
        }
    }

    MagicSourceInstance* pSource = it->second;
    bool bUsedUp = false;
    if ((pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ENCHANTMENT
         && pSource->m_kSourceCombo.m_pEnchantment->m_ucCastType == ENCHANTMENT_CAST_ONCE)
        || pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ALCHEMY) bUsedUp = true;
    if ((pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ENCHANTMENT
         && pSource->m_kSourceCombo.m_pEnchantment->m_ucCastType == ENCHANTMENT_CAST_ON_STRIKE
         && pSource->m_kCastingItem.m_pObject
         && (pSource->m_kCastingItem.m_pObject->m_kObjectType.Get() == OBJECT_TYPE_MOBILE_PROJECTILE
             || pSource->m_kCastingItem.m_pObject->m_kObjectType.Get() == OBJECT_TYPE_AMMO))
        || bUsedUp) {
        delete pSource->m_kCastingItem.m_pItemData;
        pSource->m_kCastingItem.m_pItemData = 0;
        if (pSource->m_kCastingItem.m_pObject->m_kObjectType.Get() == OBJECT_TYPE_MOBILE_PROJECTILE) {
            ((MobileProjectile*)pSource->m_kCastingItem.m_pObject)->m_ucFlagExpire = 1;
        }
        if (pSource->m_kSourceCombo.m_ucSourceType == MAGIC_SOURCE_ALCHEMY && !pSource->m_kCastingItem.m_pObject->GetSourceMod()) {
            g_pDataHandler->GetNonDynamicData()->DeleteObject((Object*)pSource->m_kCastingItem.m_pObject);
            delete pSource->m_kCastingItem.m_pObject;
            pSource->m_kCastingItem.m_pObject = 0;
        }
    }
    delete it->second;
    m_mapSerialToInstance.erase(it);
}
