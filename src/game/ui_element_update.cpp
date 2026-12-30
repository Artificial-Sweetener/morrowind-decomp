// Laying out a menu and bringing its scene nodes up to date.
#include <game/game.h>
#include <game/load_screen_manager.h>
#include <game/ui.h>
#include <game/world_controller.h>
#include <ni/NiAVObject.h>

static inline bool IsRoot(const Element* pElement) { return pElement == g_pUIMainRoot || pElement == g_pUIHelpRoot; }

// Expanded here; ui_element_scene.cpp and ui_element.cpp have the copies that are called.
inline void Element::UpdateNodes() {
    SetSceneNodeCulled(m_bVisible);
    if (m_bVisible) {
        if (m_bFlagColourChanged) UpdateSceneColour();
        if (m_bFlagContentChanged) UpdateLayoutContent();
        if (m_bVisible) {
            for (Element** pp = m_vChildren.begin(); pp != m_vChildren.end(); ) (*pp++)->UpdateNodes();
        }
    }
}

inline void Element::UpdateSceneGraph() {
    if (m_bVisible) {
        if (m_bFlagPosChanged) UpdateScreenPosition();
        if (m_pSceneNode) UpdateElementSceneNode();
        for (Element** pp = m_vChildren.begin(); pp != m_vChildren.end(); ) (*pp++)->UpdateSceneGraph();
        m_bFlagPosChanged = false;
        m_bFlagSizeChanged = false;
        m_bFlagVisibilityChanged = false;
    }
}

// The second half of an update: the scene, and the menu's own handler.
static inline void UpdateMenuScene(Element* pMenu) {
    pMenu->UpdateSceneGraph();
    if (IsRoot(pMenu->m_pParent)) {
        NiAVObject* pNode = pMenu->m_pSceneNode;
        if (pNode && pMenu->m_bVisible && !pNode->GetAppCulled()) pNode->Update(0.0f, false, true);
    }
    UIEventCallback pfnUpdate = (UIEventCallback)pMenu->GetProperty(UI_PROPERTY_UPDATE, 0x20, 0, 0).m_pPointer;
    if (pfnUpdate && pMenu->GetPropertyShort(UI_PROPERTY_UPDATE_DISABLE, 0) != UI_PROPERTY_TRUE) pfnUpdate(pMenu, UI_PROPERTY_UPDATE, 0, 0, pMenu);
}

void Element::PerformLayout(bool bUpdateTimestamp) {   // 0x00583b70
    if (m_pSceneNode && m_pSceneNode->GetAppCulled() && !m_bVisibleAtLastUpdate) {
        if (bUpdateTimestamp) m_iUpdateReqTimestamp = 0;
        return;
    }
    UIEventCallback pfnPreUpdate = (UIEventCallback)GetProperty(UI_PROPERTY_PRE_UPDATE, 0x20, 0, 0).m_pPointer;
    if (pfnPreUpdate && GetProperty(UI_PROPERTY_UPDATE_DISABLE, 0x10, 0, 0).m_eProperty != UI_PROPERTY_TRUE) pfnPreUpdate(this, UI_PROPERTY_PRE_UPDATE, 0, 0, this);
    UpdateNodes();
    UpdateSizes();
    PlaceChildren();
    AlignChildren();
    AlignMenu();
    UpdateAbsolutePosition();
    UpdateClipRectTree();
    if (bUpdateTimestamp) {
        if (g_pGame && g_pGame->m_pLoadScreenManager) {
            g_pGame->m_pLoadScreenManager->LockMovie();
            UpdateMenuScene(this);
            g_pGame->m_pLoadScreenManager->UnlockMovie();
        } else {
            UpdateMenuScene(this);
        }
    }
    if (IsRoot(m_pParent) && (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_MENUS_DISABLED) && m_pSceneNode) m_pSceneNode->SetAppCulled(true);
    if (bUpdateTimestamp) m_iUpdateReqTimestamp = 0;
}
