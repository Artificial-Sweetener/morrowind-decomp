// TES3::NPCInstance: choosing what an NPC wears.
#include <string.h>
#include <game/armor.h>
#include <game/body_part_manager.h>
#include <game/clothing.h>
#include <game/data_handler.h>
#include <game/game_setting.h>
#include <game/game_setting_ids.h>
#include <game/item_data.h>
#include <game/npc.h>
#include <game/object_type.h>
#include <game/race.h>
#include <game/reference.h>
#include <game/skill.h>
#include <game/weapon.h>

const int WEAPON_SKILL_COUNT = 6;
const int WEARABLE_PART_COUNT = 7;

static inline bool CoversHead(Armor* pItem) {
    bool bCovers = false;
    for (int i = 0; i < WEARABLE_PART_COUNT && !bCovers; i++) {
        if (pItem->m_akParts[i].m_cPart == BODY_PART_HEAD) bCovers = true;
    }
    return bCovers;
}

// For Armor and Clothing.
template <class T> static inline bool CoversFoot(T* pItem) {
    bool bCovers = false;
    for (int i = 0; i < WEARABLE_PART_COUNT && !bCovers; i++) {
        if (pItem->m_akParts[i].m_cPart == BODY_PART_LEFT_FOOT
            || pItem->m_akParts[i].m_cPart == BODY_PART_RIGHT_FOOT) bCovers = true;
    }
    return bCovers;
}

// The place in g_aiWeaponSkills of the highest skill not tried yet, or -1.
static inline int FindBestWeaponSkill(NPC* pNPC, const bool* pbTried) {
    int iBest = -1;
    int iBestValue = 0;
    for (int i = 0; i < WEAPON_SKILL_COUNT; i++) {
        int iValue = pNPC->m_aucSkills[g_aiWeaponSkills[i]];
        if (iValue > iBestValue && !pbTried[i]) {
            iBestValue = iValue;
            iBest = i;
        }
    }
    return iBest;
}

// Puts on the most valuable clothing, the armour that protects best and the
// strongest weapon for the best skill that has one. Beast races leave out what
// covers their feet, and helmets that cover the whole head.
void NPCInstance::ReevaluateEquipment() {   // 0x004d9a20
    if (!(m_kInventory.m_ucFlags & 1)) return;
    if (!_stricmp(m_pNPC->GetObjectID(), "Player1stPerson")) return;

    for (IteratedList::Node* p = m_kInventory.m_kItemStacks.GetFirst(); p; p = m_kInventory.m_kItemStacks.GetNext()) {
        ItemStack* pStack = (ItemStack*)p->m_pData;
        ItemData* pItemData = 0;
        float fWorn = 0.0f;
        float fSkill = m_pNPC->m_aucSkills[SKILL_UNARMORED];
        float fUnarmored = (fSkill * g_pDataHandler->GetGameSetting(GMST_fUnarmoredBase1)->m_fValue)
            * (fSkill * g_pDataHandler->GetGameSetting(GMST_fUnarmoredBase2)->m_fValue);
        if (pStack->m_pVariables) pItemData = pStack->m_pVariables->m_pData[0];
        switch (pStack->m_pObject->m_kObjectType.Get()) {
        case OBJECT_TYPE_ARMOR: {
            Armor* pArmor = (Armor*)pStack->m_pObject;
            float fRating = pArmor->CalculateArmorRatingForNPC(m_pNPC);
            EquipmentStack* pWorn = GetEquippedArmorBySlot(pArmor->m_iSlot);
            if (GetRace()->GetBeast() && CoversHead(pArmor)) break;
            if (GetRace()->GetBeast() && CoversFoot(pArmor)) break;
            if (pWorn) fWorn = ((Armor*)pWorn->m_pObject)->CalculateArmorRatingForNPC(m_pNPC);
            if (fRating > fWorn && fRating > fUnarmored) EquipItem(pStack->m_pObject, pItemData, 0, 0);
            break;
        }
        case OBJECT_TYPE_CLOTHING: {
            Clothing* pClothing = (Clothing*)pStack->m_pObject;
            EquipmentStack* pWorn = GetEquippedClothingBySlot(pClothing->m_cSlot);
            if (GetRace()->GetBeast() && CoversFoot(pClothing)) break;
            if (!pWorn || pClothing->GetValue() > pWorn->m_pObject->GetValue()) EquipItem(pStack->m_pObject, pItemData, 0, 0);
            break;
        }
        }
    }

    bool abTried[WEAPON_SKILL_COUNT];
    memset(abTried, 0, sizeof(abTried));
    for (int iTry = 0; iTry < WEAPON_SKILL_COUNT; iTry++) {
        int iSkill = FindBestWeaponSkill(m_pNPC, abTried);
        if (iSkill == -1) break;
        unsigned int uiBestDamage = 0;
        ItemStack* pBest = 0;
        for (IteratedList::Node* p = m_kInventory.m_kItemStacks.GetFirst(); p; p = m_kInventory.m_kItemStacks.GetNext()) {
            ItemStack* pStack = (ItemStack*)p->m_pData;
            if (pStack->m_pObject->m_kObjectType.Get() == OBJECT_TYPE_WEAPON) {
                WeaponData* pData = (WeaponData*)&((Weapon*)pStack->m_pObject)->m_fWeight;
                if (g_aiWeaponTypeSkills[pData->m_cWeaponType] == g_aiWeaponSkills[iSkill]) {
                    if (pData->m_ucChopMax >= uiBestDamage) {
                        uiBestDamage = pData->m_ucChopMax;
                        pBest = pStack;
                    }
                    if (pData->m_ucSlashMax >= uiBestDamage) {
                        uiBestDamage = pData->m_ucSlashMax;
                        pBest = pStack;
                    }
                    if (pData->m_ucThrustMax >= uiBestDamage) {
                        uiBestDamage = pData->m_ucThrustMax;
                        pBest = pStack;
                    }
                }
            }
        }
        if (pBest) {
            ItemData* pItemData = 0;
            if (pBest->m_pVariables) pItemData = pBest->m_pVariables->m_pData[0];
            EquipItem(pBest->m_pObject, pItemData, 0, 0);
            break;
        }
        abTried[iSkill] = true;
    }

    Reference* pReference = (Reference*)m_pReferenceToThis;
    if (pReference && pReference->m_kObjectType.Get() == OBJECT_TYPE_REFERENCE && pReference->GetAttachedBodyPartManager()) {
        SetupBodyParts(pReference);
    }
}
