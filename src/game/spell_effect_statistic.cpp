// What the effects on attributes, skills and the like do to a statistic.
#include <game/spell_effects.h>
#include <game/statistic.h>

// Whether anything changed. A change of the base keeps the part of it that is left.
bool ModStatisticByEffect(Statistic* pStat, float fDelta, bool bModBase, bool bCapHigh, bool bCapLow) {   // 0x00519850
    bool bChanged = true;
    if (bModBase) {
        float fBase = pStat->GetBase();
        float fNormalized = pStat->GetNormalized();
        pStat->ModBaseWithCaps(fDelta, false, bCapHigh);
        if (pStat->GetBase() == fBase) {
            bChanged = false;
        } else {
            pStat->SetCurrentCapped(pStat->GetBase() * fNormalized, false);
        }
    } else {
        float fCurrent = pStat->GetCurrent();
        pStat->ModCurrentWithCaps(fDelta, bCapLow, bCapHigh, false);
        if (pStat->GetCurrent() == fCurrent) bChanged = false;
    }
    return bChanged;
}
