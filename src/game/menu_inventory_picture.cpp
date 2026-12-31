// The equipped item under the cursor on the inventory menu's character picture.
#include <stdlib.h>
#include <game/actor.h>
#include <game/body_part_manager.h>
#include <game/mobile.h>
#include <game/mouse_controller.h>
#include <game/node_transform.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/render_target.h>
#include <game/ui.h>
#include <game/world_controller.h>

extern UI_ID g_idMenuInventory;                   // 0x007d3988
extern UI_ID g_idMenuInventory_CharacterImage;    // 0x007d3a9c

static inline int GetOuterWidth(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iWidth == UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedWidth();
    return abs(pElement->m_iWidth);
}

static inline int GetOuterHeight(Element* pElement) {
    if (pElement->m_pParent && pElement->m_iHeight == UI_PROPERTY_INHERIT) return pElement->m_pParent->GetResolvedHeight();
    return abs(pElement->m_iHeight);
}

static inline BodyPartManager* GetPlayerBodyParts() {
    Reference* pReference = g_pWorldController->GetMobilePlayer()->m_pReference;
    return (BodyPartManager*)pReference->GetAttachedBodyPartManager();
}

static inline bool IsBusy(unsigned char c) {
    return c == 0x13 || c == 0x12;
}

void* UI_GetCharacterImageItem() {   // 0x005cdd70
    BaseObject* pItem = 0;
    Element* pMenu = UI_FindMenu(g_idMenuInventory);
    if (pMenu) {
        Element* pImage = pMenu->FindChild(g_idMenuInventory_CharacterImage);
        unsigned char ucState = g_pWorldController->GetMobilePlayer()->m_kActionData.m_ucAnimStateAttack;
        if (IsBusy(ucState)) return 0;

        float fLeft = (float)pImage->m_iAbsoluteX;
        float fTop = (float)pImage->m_iAbsoluteY;
        float fWidth = (float)GetOuterWidth(pImage);
        int iHeight = GetOuterHeight(pImage);
        MouseController* pMouse = g_pWorldController->m_pMouseController;
        float fX = ((int)pMouse->m_fCursorX - fLeft) / fWidth;
        float fDY = (int)pMouse->m_fCursorY - fTop;
        float fH = (float)iHeight;
        float fY = -(fDY / fH);
        if (fX > 0.0f && fX < 1.0f && fY > 0.0f && fY < 1.0f) {
            unsigned short usPart = ((WorldControllerRenderTarget*)g_pWorldController->m_aCharacterRenderTarget)
                                        ->GetPickedPart(fX, fY);
            if (usPart < 0x1b) {
                if (usPart == 0x19) {
                    pItem = g_pWorldController->GetMobilePlayer()->m_pReadiedWeapon->m_pObject;
                } else {
                NodeTransform* pNode = (NodeTransform*)GetPlayerBodyParts()->GetActiveBodyPartNode(2, usPart);
                if (!pNode) pNode = (NodeTransform*)GetPlayerBodyParts()->GetActiveBodyPartNode(1, usPart);
                BodyPartManager* pManager = GetPlayerBodyParts();
                while (pNode && !pItem) {
                    pItem = pManager->GetItemForNode((NiNode*)pNode);
                    pNode = (NodeTransform*)pNode->GetParent();
                }
                }
            }
        }
    }
    return pItem;
}
