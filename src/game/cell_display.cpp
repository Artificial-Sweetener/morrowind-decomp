// Drawing a cell's object roots.
#include <ni/NiCamera.h>
#include <ni/NiNode.h>
#include <game/cell.h>
#include <game/cell_scene_node.h>
#include <game/mobile.h>
#include <game/world_controller.h>

void Cell::DisplayObjects(float fTime) {
    NiCamera* pCamera = g_pWorldController->m_kArmCamera.m_kCameraData.GetCamera();
    if (g_pWorldController->GetMobilePlayer()->Is3rdPerson()) {
        pCamera = g_pWorldController->m_kWorldCamera.m_kCameraData.GetCamera();
    }
    if (m_pStaticObjectsRoot) ((CellSceneNode*)(NiNode*)m_pStaticObjectsRoot)->Display(fTime, pCamera);
    if (m_pPickObjectsRoot) ((CellSceneNode*)(NiNode*)m_pPickObjectsRoot)->Display(fTime, pCamera);
}
