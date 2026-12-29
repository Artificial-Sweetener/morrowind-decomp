// TES3::NonDynamicData: making new cells, and references to objects with their
// models.
#include <math.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/empty_node.h>
#include <game/leveled_list.h>
#include <game/light.h>
#include <game/node_cast.h>
#include <game/node_transform.h>
#include <game/object.h>
#include <game/point_argument.h>
#include <game/reference.h>
#include <game/static.h>
#include <game/stl_list.h>
#include <game/unit_vector.h>
#include <game/util.h>
#include <game/vector3.h>
#include <ni/NiPoint3.h>

// NonDynamicData::GetOrCreateExteriorCell takes its point by value, copied
// with a call.
struct ExteriorCellSource {
    Cell* GetOrCreateExteriorCell(PointArgument kPosition, bool* pbCreated);   // 0x004c1730
};

// What GetWorldBound points to.
struct WorldBound {
    NiPoint3 m_kCentre;   // +0x00
    float m_fRadius;      // +0x0C
};

#define FISH_LIST_ID "h2o_all_lev-2"   // the leveled creatures living in water
#define FISH_RANGE 7892                  // how far into the cell they are put
#define FISH_DEPTH -1748                 // how deep at most
#define FISH_SCHOOL_SIZE 5               // more than this are of one kind and stay together
#define FISH_SCHOOL_RADIUS 100.0f

// A new exterior cell gets up to nine random fish, unless it comes from a
// game file.
Cell* NonDynamicData::CreateCell(const char* pcName, int iGridX, int iGridY) {
    Cell* pCell = new Cell;
    pCell->Cell::SetName(pcName);
    StlList::Node* pNode = new StlList::Node;
    pNode->m_pData = pCell;
    m_pCells->AddNodeTail(pNode);
    pCell->SetInterior(false);
    pCell->SetCellFlags(2);
    pCell->SetGridX(iGridX);
    pCell->SetGridY(iGridY);
    if (!m_bIsModifyingMasters && !m_bIsSavingOrLoading) {
        LeveledCreature* pFishList = (LeveledCreature*)m_pAllObjectsById->Find(FISH_LIST_ID);
        if (pFishList) {
            int iCount = TES3_Rand(0) % 10;
            if (iCount > FISH_SCHOOL_SIZE) {
                BaseObject* pFish = pFishList->Resolve();
                if (pFish) {
                    NiPoint3 kSchool;
                    kSchool.x = (float)((iGridX << 13) + TES3_Rand(0) % FISH_RANGE);
                    kSchool.y = (float)((iGridY << 13) + TES3_Rand(0) % FISH_RANGE);
                    kSchool.z = (float)-(TES3_Rand(0) % FISH_DEPTH);
                    for (int i = iCount; i; i--) {
                        UnitVector kOffset;
                        kOffset.x = (float)(TES3_Rand(0) % 1000);
                        kOffset.y = (float)(TES3_Rand(0) % 1000);
                        kOffset.z = (float)(TES3_Rand(0) % 1000);
                        kOffset.Unitize();
                        kOffset.x *= FISH_SCHOOL_RADIUS;
                        kOffset.y *= FISH_SCHOOL_RADIUS;
                        kOffset.z *= FISH_SCHOOL_RADIUS;
                        Reference* pReference = new Reference;
                        pReference->m_pBaseObject = (PhysicalObject*)pFish;
                        pReference->m_kPosition = NiPoint3(kSchool.x + kOffset.x, kSchool.y + kOffset.y, kSchool.z + kOffset.z);
                        pCell->InsertReference(pReference);
                    }
                }
            } else {
                for (int i = iCount; i; i--) {
                    BaseObject* pFish = pFishList->Resolve();
                    if (pFish) {
                        Reference* pReference = new Reference;
                        pReference->m_pBaseObject = (PhysicalObject*)pFish;
                        pReference->m_kPosition.x = (float)((iGridX << 13) + TES3_Rand(0) % FISH_RANGE);
                        pReference->m_kPosition.y = (float)((iGridY << 13) + TES3_Rand(0) % FISH_RANGE);
                        pReference->m_kPosition.z = (float)-(TES3_Rand(0) % FISH_DEPTH);
                        pCell->InsertReference(pReference);
                    }
                }
            }
        }
    }
    return pCell;
}

// The reference's model; door and travel markers get an empty node instead.
static inline NiNode* LoadReferenceNode(Reference* pReference, BaseObject* pObject) {
    if (pObject == (BaseObject*)g_pDoorMarker || pObject == (BaseObject*)g_pTravelMarker) return new EmptyNode;
    return pReference->GetSceneGraphNode();
}

// The longest side of the object's box.
static inline float GetLargestSize(PhysicalObject* pObject) {
    NiPoint3 akCorners[2];
    float fSize = pObject->GetBoundingBoxMax(&akCorners[0])->x - pObject->GetBoundingBoxMin(&akCorners[1])->x;
    float fSizeY = pObject->GetBoundingBoxMax(&akCorners[1])->y - pObject->GetBoundingBoxMin(&akCorners[0])->y;
    if (fSizeY > fSize) fSize = fSizeY;
    float fSizeZ = pObject->GetBoundingBoxMax(&akCorners[1])->z - pObject->GetBoundingBoxMin(&akCorners[0])->z;
    if (fSizeZ > fSize) fSize = fSizeZ;
    return fSize;
}

// Without a reference a new one is made and put in front of the position,
// where pOrientation is the direction and comes back scaled.
Reference* NonDynamicData::PlaceReference(PhysicalObject* pObject, NiPoint3* pPosition, NiPoint3* pOrientation,
                                          bool& rbCellCreated, Reference* pReference, Cell* pCell) {
    NiNode* pParent = 0;
    bool bNew = false;
    if (!pObject) return 0;
    if (!pObject->IsBoundObject()) {
        ReportWarning("Trying to create reference for non-BoundObject '%s'.", pObject->GetObjectID());
        return 0;
    }
    if (!pReference) {
        pReference = new Reference;
        bNew = true;
    }
    pReference->SetObjectModified(true);
    ReferencePlacement* pPlacement = (ReferencePlacement*)&pReference->m_pBaseObject;
    if (bNew) {
        pPlacement->m_kOrientation = NiPoint3::ZERO;
    } else {
        pPlacement->m_kOrientation = *pOrientation;
    }
    pPlacement->m_pBaseObject = pObject;
    pObject->SetFlag80(true);
    pReference->SetPlacement(pPlacement);
    NiNode* pNode = LoadReferenceNode(pReference, pObject);
    if (!pNode) {
        ReportWarning("Object \"%s\" model \"%s\" not found.\r\nThe reference will NOT be added.\r\n",
            pObject->GetObjectID(), pObject->GetModelPath());
        delete pReference;
        return 0;
    }
    if (bNew) {
        float fDistance = GetLargestSize(pObject) * 2.5f + 60.0f;
        if (fDistance > 4096.0f) fDistance = 4096.0f;
        pOrientation->x *= fDistance;
        pOrientation->y *= fDistance;
        pOrientation->z *= fDistance;
        pPosition->x += pOrientation->x;
        pPosition->y += pOrientation->y;
        pPosition->z += pOrientation->z;
        if (!g_pDataHandler->m_pCurrentInteriorCell) {
            float fLandHeight;
            g_pDataHandler->GetLandHeightAtPosition(pPosition, &fLandHeight);
            if (pPosition->z < fLandHeight) pPosition->z = fLandHeight;
        }
    }
    if (!pCell) pCell = ((ExteriorCellSource*)this)->GetOrCreateExteriorCell(*pPosition, &rbCellCreated);
    if (bNew) pCell->InsertReference(pReference);
    NiNode* pRoot = pCell->GetOrCreateStaticObjectsRoot();
    // Items, actors, doors and lights that can be carried go under the pick root.
    switch (pObject->m_kObjectType.Get()) {
    case 'HGIL':
        if (!(((Light*)pObject)->m_uiFlags & 2)) break;
    case 'KOOB': case 'CSIM': case 'APPA': case 'AERC': case 'APER': case 'BORP':
    case 'ITCA': case 'HCLA': case 'KCOL': case 'ROOD': case 'PAEW': case 'OMMA':
    case 'OMRA': case 'RGNI': case 'TNOC': case 'TOLC': case '_CPN':
        pRoot = pCell->GetOrCreatePickObjectsRoot();
        break;
    }
    if (pRoot && IsKindOf(pRoot, &NiNode::m_RTTI)) pParent = pRoot;
    NODE_TRANSFORM(pNode)->SetLocalPosition(*pPosition);
    NODE_TRANSFORM(pNode)->SetLocalRotation(pReference->GetRotationMatrix(false));
    if (pParent) {
        pParent->AttachChild(pNode, true);
        float fScale = pObject->GetScale();
        if (!bNew) fScale *= pReference->GetScale();
        NODE_TRANSFORM(pNode)->m_fLocalScale = (float)fabs(fScale);
        pParent->Update(0.0f, false, true);
    }
    pPlacement->m_kPosition = *pPosition;
    pNode->UpdateEffects();
    pNode->UpdateProperties();
    pNode->Update(0.0f, false, true);
    return pReference;
}

// The new reference is put in front of the position, further away for a bigger
// model. pOrientation is used as the direction, so it comes back scaled.
Reference* NonDynamicData::CreateReference(Object* pObject, NiPoint3* pPosition, NiPoint3* pOrientation) {
    if (!pObject->IsBoundObject()) {
        ReportWarning("Trying to create reference for non-BoundObject '%s'.", pObject->GetObjectID());
        return 0;
    }
    Reference* pReference = new Reference;
    pReference->SetObjectModified(true);
    ReferencePlacement* pPlacement = (ReferencePlacement*)&pReference->m_pBaseObject;
    pPlacement->m_kOrientation = *pOrientation;
    pPlacement->m_pBaseObject = (PhysicalObject*)pObject;
    pObject->SetFlag80(true);
    pReference->SetPlacement(pPlacement);
    NiNode* pNode = LoadReferenceNode(pReference, pObject);
    if (!pNode) {
        ReportWarning("Object \"%s\" model \"%s\" not found.\r\nThe reference will NOT be added.\r\n",
            pObject->GetObjectID(), pObject->GetModelPath());
        delete pReference;
        return 0;
    }
    float fRadius = ((WorldBound*)pNode->GetWorldBound())->m_fRadius;
    float fDistance = 5.0f * fRadius + 60.0f;
    pOrientation->x *= fDistance;
    pOrientation->y *= fDistance;
    pOrientation->z *= fDistance;
    pPosition->x += pOrientation->x;
    pPosition->y += pOrientation->y;
    pPosition->z += pOrientation->z;
    NODE_TRANSFORM(pNode)->SetLocalPosition(*pPosition);
    NODE_TRANSFORM(pNode)->SetLocalRotation(pReference->GetRotationMatrix(false));
    pPlacement->m_kPosition = *pPosition;
    pReference->SetAttachedPosition(*pPosition);
    pReference->SetAttachedOrientation(*pOrientation);
    pNode->UpdateProperties();
    pNode->UpdateEffects();
    pNode->Update(0.0f, false, true);
    return pReference;
}

Reference* NonDynamicData::CreateReferenceWithModel(BaseObject* pObject, const NiPoint3& kPosition, const NiPoint3& kOrientation,
                                                    bool bAddToCell, Reference* pReference) {
    if (!pObject->IsBoundObject()) {
        ReportWarning("Trying to create reference for non-BoundObject '%s'.", pObject->GetObjectID());
        return 0;
    }
    if (!pReference) pReference = new Reference;
    pReference->SetObjectModified(true);
    ReferencePlacement* pPlacement = (ReferencePlacement*)&pReference->m_pBaseObject;
    pPlacement->m_kOrientation = kOrientation;
    pPlacement->m_kPosition = kPosition;
    pPlacement->m_pBaseObject = (PhysicalObject*)pObject;
    pObject->SetFlag80(true);
    pReference->SetPlacement(pPlacement);
    NiNode* pNode = LoadReferenceNode(pReference, pObject);
    if (!pNode) {
        ReportWarning("Object \"%s\" model \"%s\" not found.\r\nThe reference will NOT be added.\r\n",
            pObject->GetObjectID(), pObject->GetModelPath());
        delete pReference;
        return 0;
    }
    if (bAddToCell) {
        Cell* pCell = g_pDataHandler->m_pCurrentInteriorCell;
        if (!pCell) {
            bool bCreated;
            pCell = ((ExteriorCellSource*)this)->GetOrCreateExteriorCell(kPosition, &bCreated);
        }
        pCell->InsertReference(pReference);
    }
    pNode->UpdateProperties();
    pNode->UpdateEffects();
    pNode->Update(0.0f, false, true);
    return pReference;
}
