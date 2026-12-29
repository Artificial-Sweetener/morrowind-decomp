// Landscape: setting up the textures of its shapes again.
#include <string.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/land_texture.h>
#include <game/landscape_geometry.h>
#include <game/node_children.h>
#include <game/node_properties.h>
#include <game/node_transform.h>

// From the corner of a shape to a point inside its first field.
#define INTO_FIELD 1.0f

static inline NiPoint3 Sum(const NiPoint3& kA, const NiPoint3& kB) {
    return NiPoint3(kA.x + kB.x, kA.y + kB.y, kA.z + kB.z);
}

static inline void Move(NiPoint3& kPoint, const NiPoint3& kBy) {
    kPoint.x += kBy.x;
    kPoint.y += kBy.y;
    kPoint.z += kBy.z;
}

static inline void RemoveFrom(PropertyList& kProperties, NiProperty* pProperty) { kProperties.Remove(pProperty); }

static inline void RemoveProperty(NiAVObject* pObject, NiProperty* pProperty) {
    RemoveFrom(NODE_PROPERTIES(pObject)->m_kProperties, pProperty);
}

void Landscape::RefreshTextures(int iUnused) {   // 0x004cc490
    Landscape* apNeighbours[8];
    memset(apNeighbours, 0, sizeof(apNeighbours));
    if (!(m_uiDataFlags & LAND_HAS_SHAPES) || !apNeighbours || !(m_uiDataFlags & LAND_HAS_TEXTURES)) return;
    IteratedList* pLandTextures = g_pDataHandler->GetNonDynamicData()->GetLandTextures();
    for (int i = 0; i < LAND_SQUARES; i++) {
        NiPoint3 kSquare = Sum(NODE_TRANSFORM(m_spSceneNode)->GetLocalPosition(), NODE_TRANSFORM(m_apSquareNodes[i])->GetLocalPosition());
        NiPoint3 kIntoShape = Sum(kSquare, NiPoint3(INTO_FIELD, INTO_FIELD, 0.0f));
        for (int j = 0; j < LAND_SHAPES; j++) {
            NiAVObject* pShape = NODE_CHILDREN(m_apSquareNodes[i])->GetAt(j);
            LandTexture* pDefault = g_pDefaultLandTexture;
            // The original does not use what it finds here: every shape gets the default texture.
            if (m_aasTextures[i][j] != -1) pLandTextures->GetAt(m_aasTextures[i][j]);
            NiProperty* pProperty = pShape->GetProperty(PROPERTY_TEXTURING);
            while (pProperty) {
                RemoveProperty(pShape, pProperty);
                pProperty = pShape->GetProperty(PROPERTY_TEXTURING);
            }
            if (!pDefault->GetDeleted()) {
                NODE_PROPERTIES(pShape)->AttachProperty(pDefault->GetProperty(0));
                pShape->UpdateProperties();
                pShape->UpdateEffects();
            }
            NiPoint3 kPosition;
            GetVertex(i, g_apusLandSquareVertices[j][0], &kPosition);
            Move(kPosition, kIntoShape);
            LandPoint kPoint;
            if (FindPoint(&kPoint, &kPosition, false)) BlendTextureAt(&kPoint, apNeighbours);
            pShape->UpdateProperties();
            pShape->UpdateEffects();
        }
    }
}
