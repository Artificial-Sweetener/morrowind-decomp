// MagicInstanceController: the serial numbers of the casts by a caster, from an
// item, or at work on a target.
#include <game/magic_instance.h>
#include <game/mobile.h>

// Original bug: when the cast after uiPrevious is not pCaster's, the last loop
// never steps on and never ends.
// NOT MATCHING YET (0x00455410): 206 of 198 bytes with Service Pack 5: the original calls the
// tree's _Min for the third step, ours is inlined.
unsigned int MagicInstanceController::GetSerialForReference(Reference* pCaster, unsigned int uiPrevious) {   // 0x00455410
    CasterMap::iterator it;
    it = m_mapReferenceToSerial.find(pCaster);
    if (it == m_mapReferenceToSerial.end()) return 0;
    if (!uiPrevious) return it->second;
    for (++it; it != m_mapReferenceToSerial.end(); ++it) {
        if (uiPrevious == it->second) break;
    }
    if (it != m_mapReferenceToSerial.end()) {
        ++it;
        while (it != m_mapReferenceToSerial.end()) {
            if (pCaster == it->first) return it->second;
        }
    }
    return 0;
}

// NOT MATCHING YET (0x004554e0): exact with Visual C++ 6 Service Pack 5's compiler; the release
// one reads the iterator find returns through the returned pointer, not from its own copy.
unsigned int MagicInstanceController::GetSerialForItem(ItemData* pItemData, unsigned int uiPrevious) {   // 0x004554e0
    ItemMap::iterator it;
    it = m_mapItemDataToSerial.find(pItemData);
    if (it == m_mapItemDataToSerial.end()) return 0;
    if (!uiPrevious) return it->second;
    // Original bug: this should stop at uiPrevious. It runs to the end, so with a
    // uiPrevious the result is always 0.
    while (++it != m_mapItemDataToSerial.end()) {
    }
    if (it != m_mapItemDataToSerial.end()) {
        while (++it != m_mapItemDataToSerial.end()) {
            if (pItemData == it->first) return it->second;
        }
    }
    return 0;
}

unsigned int MagicInstanceController::GetSerialForTarget(MobileActor* pTarget, unsigned int uiPrevious) {   // 0x004555b0
    if (!pTarget) return 0;
    ActiveMagicEffectList* pEffects = &pTarget->m_kActiveMagicEffects;
    if (!pEffects || !pEffects->m_uiCount) return 0;
    ActiveMagicEffectNode* pNode;
    if (!uiPrevious) {
        pNode = pEffects->m_pHead->m_pNext;
    } else {
        bool bFound = false;
        for (pNode = pEffects->m_pHead->m_pNext; pNode != pEffects->m_pHead; pNode = pNode->m_pNext) {
            if (pNode->m_kData.m_uiMagicInstanceSerial == uiPrevious) bFound = true;
            else if (bFound) break;
        }
    }
    if (pNode != pEffects->m_pHead) return pNode->m_kData.m_uiMagicInstanceSerial;
    return 0;
}
