// MobilePlayer::UpdateVisuals: what follows the player around after a move.
#include <math.h>
#include <game/actor.h>
#include <game/actor_animation_controller.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/mobile.h>
#include <game/node_transform.h>
#include <game/race.h>
#include <game/reference.h>
#include <game/water_controller.h>
#include <game/world_controller.h>

#define CELL_SHIFT 13                // a cell is 8192 units wide
#define CELL_SIZE 8192
#define FOG_SHIFT 9                  // and has 16 squares of fog each way
#define FOG_UPDATE_DISTANCE 256.0f

// Set when the references to collide with are out of date. Working name.
enum { MOBILE_BIT_COLLISION_REFERENCES_OLD = 6 };

// How far one point is from another. Working type.
struct Offset : public NiPoint3 {
    Offset(float fX, float fY, float fZ) {
        x = fX;
        y = fY;
        z = fZ;
    }
    float GetLength() const { return (float)sqrt(x * x + y * y + z * z); }
};

static inline Offset operator-(const NiPoint3& kTo, const NiPoint3& kFrom) {
    return Offset(kTo.x - kFrom.x, kTo.y - kFrom.y, kTo.z - kFrom.z);
}

// The map menu's grid of cell images. Working names.
class MapController {
public:
    bool HasCell(Cell* pCell);                                                   // 0x00420ce0
    // Lift the fog of war round a square of a cell outside, or a point inside.
    void SetSquareSeen(Cell* pCell, unsigned short usX, unsigned short usY);     // 0x00420420
    void SetInteriorSeen(Cell* pCell, float fX, float fY);                       // 0x00420520
};

static inline MapController* GetMap() {
    return (MapController*)g_pWorldController->m_pMapController;
}

static inline int ToCell(float f) {
    return (int)f >> CELL_SHIFT;
}

static inline unsigned short ToFogSquare(float f) {
    return (unsigned short)(f - ToCell(f) * CELL_SIZE) >> FOG_SHIFT;
}

// Moves the model, the first person body and the camera along, and keeps up the
// cell, the references to collide with, the ripples and the map.
void MobilePlayer::UpdateVisuals() {   // 0x005679e0
    PlayerAnimationController* pController = m_pPlayerAnimationController;
    NODE_TRANSFORM(m_pReference->m_spSceneNode)->SetLocalPosition(m_pReference->m_kPosition);
    UpdateFirstPersonBody();
    pController->VirtualSlot08();
    pController->UpdateCameraPosition();

    int iOldX, iOldY;
    GetCellCoordinates(&iOldX, &iOldY);
    NiPoint3 kPosition;
    kPosition = *GetReferencePosition();
    int iX = ToCell(kPosition.x);
    int iY = ToCell(kPosition.y);
    if (iX != iOldX || iY != iOldY) {
        m_sCellX = iX;
        m_sCellY = iY;
        g_pDataHandler->UpdateCurrentCell();
    }

    int iSubCellX, iSubCellY;
    IteratedList* pReferences = g_pDataHandler->GetCollisionReferenceList(&GetReferencePosition()->x, &iSubCellX, &iSubCellY);
    if (m_sCollisionSubCellX != iSubCellX || m_sCollisionSubCellY != iSubCellY || GetActorBit(MOBILE_BIT_COLLISION_REFERENCES_OLD)) {
        ResetCollisionGroup();
        m_sCollisionSubCellX = iSubCellX;
        m_sCollisionSubCellY = iSubCellY;
        AddCollisionReferences(pReferences);
    }

    if (g_pDataHandler->m_pNonDynamicData->m_bIsSavingOrLoading) return;
    if (GetBasePositionIsUnderwater() && !IsUnderwater(-10.0f)) {
        // Wading makes rings as wide as the player.
        g_pDataHandler->GetWaterController()->CreateRipple(GetReference()->m_kPosition.x, GetReference()->m_kPosition.y,
            m_pReference->GetScale() * GetNPCInstance()->GetRace()->GetWeightScale(GetNPCInstance()->IsFemale()), 1.0f, false);
    }
    // What the player can see from here goes on the map.
    NiPoint3& kLastUpdate = *(NiPoint3*)m_afLastPositionOfFogOfWarUpdate;
    Offset kMoved = m_pReference->m_kPosition - kLastUpdate;
    if (kMoved.GetLength() > FOG_UPDATE_DISTANCE) {
        NiPoint3 kHere;
        kHere = m_pReference->m_kPosition;
        Cell* pCell = g_pDataHandler->GetCurrentCell();
        if (pCell && GetMap()->HasCell(pCell)) {
            if (!pCell->IsInterior()) GetMap()->SetSquareSeen(pCell, ToFogSquare(kHere.x), ToFogSquare(kHere.y));
            else GetMap()->SetInteriorSeen(pCell, kHere.x, kHere.y);
        }
        kLastUpdate = m_pReference->m_kPosition;
    }
}
