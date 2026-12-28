// WorldController: the sounds and effects the code itself uses.
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/spell_effects.h>
#include <game/world_controller.h>

void WorldController::LoadSoundsAndEffects() {   // 0x0040eec0
    LoadMagicVFX();
    NonDynamicData* pData = g_pDataHandler->m_pNonDynamicData;
    m_pSoundWeaponSwish = pData->FindSound("Weapon Swish");
    m_pSoundLightArmorHit = pData->FindSound("Light Armor Hit");
    m_pSoundMediumArmorHit = pData->FindSound("Medium Armor Hit");
    m_pSoundHeavyArmorHit = pData->FindSound("Heavy Armor Hit");
    m_pSoundHealthDamage = pData->FindSound("Health Damage");
    m_pSoundDrown = pData->FindSound("Drown");
    m_pSoundDrowningDamage = pData->FindSound("Drowning Damage");
    m_pSoundHandToHandHit = pData->FindSound("Hand To Hand Hit");
    m_pSoundHandToHandHit2 = pData->FindSound("Hand to Hand Hit 2");
    m_pSoundMiss = pData->FindSound("Miss");
    m_pSoundCriticalDamage = pData->FindSound("Critical Damage");
    m_pSoundDefaultLand = pData->FindSound("DefaultLand");
    m_pSoundDefaultLandWater = pData->FindSound("DefaultLandWater");
    if (!m_pSoundWeaponSwish) ReportWarning("Missing Combat Sound: Weapon Swish");
    if (!m_pSoundLightArmorHit) ReportWarning("Missing Combat Sound: Light Armor Hit");
    if (!m_pSoundMediumArmorHit) ReportWarning("Missing Combat Sound: Medium Armor Hit");
    if (!m_pSoundHeavyArmorHit) ReportWarning("Missing Combat Sound: Heavy Armor Hit");
    if (!m_pSoundHealthDamage) ReportWarning("Missing Combat Sound: Health Damage");
    if (!m_pSoundDrown) ReportWarning("Missing Combat Sound: Drown");
    if (!m_pSoundDrowningDamage) ReportWarning("Missing Combat Sound: Drowning Damage");
    if (!m_pSoundHandToHandHit) ReportWarning("Missing Combat Sound: Hand To Hand Hit");
    if (!m_pSoundHandToHandHit2) ReportWarning("Missing Combat Sound: Hand to Hand Hit 2");
    if (!m_pSoundMiss) ReportWarning("Missing Combat Sound: Miss");
    if (!m_pSoundCriticalDamage) ReportWarning("Missing Combat Sound: Critical Damage");
    if (!m_pSoundDefaultLand) ReportWarning("Missing Combat Sound: DefaultLand");
    if (!m_pSoundDefaultLandWater) ReportWarning("Missing Combat Sound: DefaultLandWater");
    m_pSoundMenuClick = pData->FindSound("Menu Click");
    m_pSoundMenuSize = pData->FindSound("Menu Size");
    m_pSoundItemRepair = pData->FindSound("Fx\\item\\repair");
    LoadEnchantedItemEffect();
}
