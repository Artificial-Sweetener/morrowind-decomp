// PathGrid: build the scene nodes that show the cell's waypoints.
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/empty_node.h>
#include <game/node_properties.h>
#include <game/node_transform.h>
#include <game/texture_decals.h>

// Calling through a local member pointer keeps the HasShapes call out of line in VC6.
static inline bool HasLandscapeShapes(Landscape* pLand) {
    bool (Landscape::*pfnHasShapes)() = &Landscape::HasShapes;
    return (pLand->*pfnHasShapes)();
}

void PathGrid::Show() {
    m_bUnknown14 = true;
    if (m_spSceneNode) Hide();

    NiPointer<NiNode> spNode = new EmptyNode;
    m_spSceneNode = spNode.m_pObject;
    if (!m_pCell->IsInterior() && !HasLandscapeShapes(m_pCell->GetOrCreateLandscape())) return;

    // Each texturing property owns its maps.
    TexturingProperty* pBase = new TexturingProperty;
    pBase->SetBaseTexture(0);
    NODE_PROPERTIES(m_spSceneNode)->AttachProperty(pBase);

    TexturingProperty* pOverlay = new TexturingProperty;
    ((DecalProperty*)pOverlay)->RemoveDecalMap(0);
    NODE_PROPERTIES(m_spSceneNode)->AttachProperty(pOverlay);

    NiPointer<VertexColorProperty> spColor = new VertexColorProperty;
    spColor->SetSourceMode(VertexColorProperty::SOURCE_EMISSIVE);
    spColor->SetLightingMode(VertexColorProperty::LIGHTING_EMISSIVE);
    NODE_PROPERTIES(m_spSceneNode)->AttachProperty(spColor);

    for (IteratedList::Node* pNode = m_kNodes.GetFirst(); pNode; pNode = m_kNodes.GetNext()) {
        PathGridNode* pPoint = (PathGridNode*)pNode->m_pData;
        if (pPoint) pPoint->Show(spNode, false);
        // Showing a point can move the list cursor.
        m_kNodes.m_pCursor = pNode;
    }
    NODE_TRANSFORM(m_spSceneNode)->SetLocalPosition(NiPoint3::ZERO);
    if (!m_pCell->IsInterior()) {
        Landscape* pLand = m_pCell->GetOrCreateLandscape();
        NODE_TRANSFORM(m_spSceneNode)->SetLocalPosition(NODE_TRANSFORM(pLand->m_spSceneNode)->GetWorldPosition());
    }
    NiNode* pRoot = g_pDataHandler->m_pWorldObjectRoot;
    pRoot->AttachChild(m_spSceneNode, true);
    pRoot->UpdateProperties();
    pRoot->UpdateEffects();
    pRoot->Update(0.0f, false, true);
}
