// MagicInstanceController: casting a spell known by its id.
#include <game/magic_instance.h>
#include <game/data_handler.h>
#include <game/game_setting_ids.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/vector3.h>
#include <game/world_controller.h>

// The cast with a serial number, or 0.
static inline MagicSourceInstance* FindInstance(MagicInstanceController* pController, unsigned int uiSerial) {
    if (uiSerial) {
        MagicInstanceController::SerialMap::iterator it;
        it = pController->m_mapSerialToInstance.find(uiSerial);
        if (it != pController->m_mapSerialToInstance.end()) return it->second;
    }
    return 0;
}

static inline bool IsPlayer(MobileObject* pMobile) { return pMobile == g_pWorldController->GetMobilePlayer(); }

// It takes the reference and the player themselves: given the two points, VC6
// keeps pTarget in a register instead of pCaster.
static inline float GetDistance(Reference* pFrom, MobilePlayer* pPlayer) {
    const NiPoint3* pTo = pPlayer->GetReferencePosition();
    const NiPoint3* pPosition = &pFrom->m_kPosition;
    Vector3 kDifference;
    kDifference.Set(pPosition->x - pTo->x, pPosition->y - pTo->y, pPosition->z - pTo->z);
    return (float)kDifference.GetLength();
}

// Whoever sets off a trapped object from afar with telekinesis is not its target:
// the cast then goes without one.
unsigned int MagicInstanceController::CastSpellByID(Reference* pCaster, const char* pcSpellID, float fOverrideCastChance,
                                                    Reference* pTarget) {   // 0x00454930
    unsigned int uiSerial = 0;
    MagicSourceCombo kSource;
    kSource.SetSpell((Spell*)g_pDataHandler->GetNonDynamicData()->ResolveObject(pcSpellID));
    if (kSource.m_pSpell) uiSerial = ActivateSpell(pCaster, 0, &kSource);
    MagicSourceInstance* pSource = FindInstance(this, uiSerial);
    if (pSource) {
        pSource->m_fOverrideCastChance = fOverrideCastChance;
        if (!(IsPlayer(pTarget->GetAttachedMobileObject()) && g_pWorldController->GetMobilePlayer()->HasTelekinesis()
              && GetDistance(pCaster, g_pWorldController->GetMobilePlayer())
                     > g_pWorldController->GetGameSettingValue(GMST_iMaxActivateDist))) {
            pSource->m_pTarget = pTarget;
        }
    }
    return uiSerial;
}
