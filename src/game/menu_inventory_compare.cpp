// The order of the choices in the inventory select menu.
#include <string.h>
#include <game/object.h>
#include <game/object_type.h>
#include <game/ui.h>

extern UI_ID g_idMenuInventorySelect_equipped;   // 0x007d3b78
extern UI_ID g_idMenuInventorySelect_object;     // 0x007d3b7a

static inline bool IsMarked(Element* pElement) {
    PropertyKey kKey = *(PropertyKey*)&g_idMenuInventorySelect_equipped;
    return pElement->GetProperty(kKey, 0x10, 0, 0).m_eProperty == (Property)0x80BD;
}

static inline BaseObject* GetChoiceObject(Element* pElement) {
    PropertyKey kKey;
    kKey.m_id = g_idMenuInventorySelect_object;
    return (BaseObject*)pElement->GetProperty(kKey, 8, 0, 0).m_pPointer;
}

#define TYPE_FIRST(iType) \
    if (iLeft == iType && iRight != iType) return true; \
    if (iLeft != iType && iRight == iType) return false;

bool UI_CompareInventoryChoices(Element* pLeft, Element* pRight) {   // 0x005d4420
    if (IsMarked(pLeft) && !IsMarked(pRight)) return true;
    if (!IsMarked(pLeft) && IsMarked(pRight)) return false;
    BaseObject* pItemLeft = GetChoiceObject(pLeft);
    BaseObject* pItemRight = GetChoiceObject(pRight);
    int iLeft = pItemLeft->m_kObjectType.Get();
    int iRight = pItemRight->m_kObjectType.Get();
    TYPE_FIRST(OBJECT_TYPE_WEAPON)
    TYPE_FIRST(OBJECT_TYPE_AMMO)
    TYPE_FIRST(OBJECT_TYPE_ARMOR)
    TYPE_FIRST(OBJECT_TYPE_CLOTHING)
    TYPE_FIRST(OBJECT_TYPE_ENCHANTMENT)
    TYPE_FIRST(OBJECT_TYPE_ALCHEMY)
    TYPE_FIRST(OBJECT_TYPE_INGREDIENT)
    TYPE_FIRST(OBJECT_TYPE_APPARATUS)
    if (pItemLeft->m_kObjectType.Get() > pItemRight->m_kObjectType.Get()) return true;
    if (pItemLeft->m_kObjectType.Get() < pItemRight->m_kObjectType.Get()) return false;
    return strcmp(pItemLeft->GetName(), pItemRight->GetName()) < 0;
}
