// MagicInstanceController: casting a spell known by its id.
#include <math.h>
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

static inline bool IsPlayer(MobileObject* pMobile) {
    if (pMobile == g_pWorldController->GetMobilePlayer()) return true;
    return false;
}

static inline float GetDistance(const NiPoint3& kFrom, const NiPoint3& kTo) {
    float fX = kFrom.x - kTo.x;
    float fY = kFrom.y - kTo.y;
    float fZ = kFrom.z - kTo.z;
    float fLength = fX * fX;
    fLength += fY * fY + fZ * fZ;
    return (float)sqrt(fLength);
}

// Whoever sets off a trapped object from afar with telekinesis is not its target:
// the cast then goes without one.
// NOT MATCHING YET (0x00454930): the right size, 298 bytes, but the original keeps
// the z distance in memory and pCaster in ebx rather than ebp. Tried: Vector3's
// Length and GetLength, a constructor, separate locals, and both orders of the sum.
unsigned int MagicInstanceController::CastSpellByID(Reference* pCaster, const char* pcSpellID, float fOverrideCastChance,
                                                    Reference* pTarget) {   // 0x00454930
    unsigned int uiSerial = 0;
    MagicSourceCombo kSource;
    kSource.SetSpell((Spell*)g_pDataHandler->GetNonDynamicData()->ResolveObject(pcSpellID));
    if (kSource.m_pSpell) uiSerial = ActivateSpell(pCaster, 0, &kSource);
    if (uiSerial) {
        MagicSourceInstance* pSource = FindInstance(this, uiSerial);
        if (pSource) {
            pSource->m_fOverrideCastChance = fOverrideCastChance;
            if (!(IsPlayer(pTarget->GetAttachedMobileObject()) && g_pWorldController->GetMobilePlayer()->HasTelekinesis()
                  && GetDistance(pCaster->GetPlacement()->m_kPosition, *g_pWorldController->GetMobilePlayer()->GetReferencePosition())
                         > g_pWorldController->GetGameSettingValue(GMST_iMaxActivateDist))) {
                pSource->m_pTarget = pTarget;
            }
        }
    }
    return uiSerial;
}
