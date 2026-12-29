// Landscape: blending the textures along the north and the west edge into those
// of the neighbouring cells.
#include <game/cell.h>
#include <game/landscape_geometry.h>
#include <game/node_transform.h>
#include <ni/NiNode.h>
#include <ni/NiPoint3.h>

#define SHAPE_SIZE 512.0f
#define INTO_SHAPE 1.0f            // so that a point is not on the edge of two shapes
#define TO_NEIGHBOUR 256.0f

enum { SQUARES_PER_SIDE = 4, SHAPES_PER_SIDE = 4, NORTH_WEST_VERTEX = LAND_SQUARE_VERTICES - LAND_SQUARE_SIDE };

static inline NiPoint3 Sum(const NiPoint3& kLeft, const NiPoint3& kRight) {
    return NiPoint3(kLeft.x + kRight.x, kLeft.y + kRight.y, kLeft.z + kRight.z);
}

static inline void Move(NiPoint3* pPoint, const NiPoint3& kBy) {
    pPoint->x += kBy.x;
    pPoint->y += kBy.y;
    pPoint->z += kBy.z;
}

static inline LandTexture* TextureAtPosition(Landscape* pLand, const NiPoint3* pPoint) {
    LandPoint kPoint;
    return pLand->FindPoint(&kPoint, pPoint, false) ? pLand->GetTextureAt(&kPoint) : 0;
}

// NOT MATCHING YET (0x004cbf10): the original calls LandPoint's constructor
// (0x0050f440) everywhere, NiPoint3's (0x004057e0) for the second kCorner, and
// BlendTextureAtPosition only at the end; the other uses of it are expanded. With
// those calls forced the size is right (1408) and 29 bytes differ: three of the
// additions in Move load the point first, not the distance.
void Landscape::SetNeighbours(Landscape** ppNeighbours) {   // 0x004cbf10
    if (!(m_uiDataFlags & LAND_HAS_SHAPES) || !ppNeighbours || !(m_uiDataFlags & LAND_HAS_TEXTURES)) return;
    bool bNorth = false;
    bool bWest = false;
    if (ppNeighbours[1]) bNorth = true;
    if (ppNeighbours[3]) bWest = true;
    if (!bWest && !bNorth) return;
    for (int i = 0; i < LAND_SQUARES; i++) {
        if (bNorth && i / SQUARES_PER_SIDE == SQUARES_PER_SIDE - 1) {
            NiPoint3 kSquare = Sum(NODE_TRANSFORM(m_spSceneNode)->GetLocalPosition(), NODE_TRANSFORM(m_apSquareNodes[i])->GetLocalPosition());
            NiPoint3 kCorner(kSquare.x + INTO_SHAPE, kSquare.y - INTO_SHAPE, kSquare.z);
            NiPoint3 kPosition;
            GetVertex(i, NORTH_WEST_VERTEX, &kPosition);
            Move(&kPosition, kCorner);
            float fWest = kPosition.x;
            for (int j = 0; j < SHAPES_PER_SIDE; j++) {
                kPosition.x = fWest + j * SHAPE_SIZE;
                NiPoint3 kNorthWest;
                kNorthWest.x = kPosition.x - TO_NEIGHBOUR;
                kNorthWest.y = kPosition.y + TO_NEIGHBOUR;
                kNorthWest.z = kPosition.z;
                NiPoint3 kNorth;
                kNorth.x = kPosition.x;
                kNorth.y = kPosition.y + TO_NEIGHBOUR;
                kNorth.z = kPosition.z;
                if (j == 0 && i % SQUARES_PER_SIDE == 0) {
                    if ((ppNeighbours[0] && TextureAtPosition(ppNeighbours[0], &kNorthWest)) || TextureAtPosition(ppNeighbours[1], &kNorth)) {
                        BlendTextureAtPosition(&kPosition, ppNeighbours);
                    }
                } else if (TextureAtPosition(ppNeighbours[1], &kNorthWest) || TextureAtPosition(ppNeighbours[1], &kNorth)) {
                    BlendTextureAtPosition(&kPosition, ppNeighbours);
                }
            }
        }
        if (bWest && i % SQUARES_PER_SIDE == 0) {
            NiPoint3 kSquare = Sum(NODE_TRANSFORM(m_spSceneNode)->GetLocalPosition(), NODE_TRANSFORM(m_apSquareNodes[i])->GetLocalPosition());
            NiPoint3 kCorner(kSquare.x + INTO_SHAPE, kSquare.y - INTO_SHAPE, kSquare.z);
            NiPoint3 kPosition;
            GetVertex(i, NORTH_WEST_VERTEX, &kPosition);
            Move(&kPosition, kCorner);
            float fNorth = kPosition.y;
            for (int j = 0; j < SHAPES_PER_SIDE; j++) {
                kPosition.y = fNorth - j * SHAPE_SIZE;
                NiPoint3 kNorthWest;
                kNorthWest.x = kPosition.x - TO_NEIGHBOUR;
                kNorthWest.y = kPosition.y + TO_NEIGHBOUR;
                kNorthWest.z = kPosition.z;
                NiPoint3 kWest;
                kWest.y = kPosition.y;
                kWest.x = kPosition.x - TO_NEIGHBOUR;
                kWest.z = kPosition.z;
                if (j == 0 && i / SQUARES_PER_SIDE == SQUARES_PER_SIDE - 1) {
                    if (!bNorth) {
                        if ((ppNeighbours[0] && TextureAtPosition(ppNeighbours[0], &kNorthWest)) || TextureAtPosition(ppNeighbours[3], &kWest)) {
                            BlendTextureAtPosition(&kPosition, ppNeighbours);
                        }
                    }
                } else if (TextureAtPosition(ppNeighbours[3], &kNorthWest) || TextureAtPosition(ppNeighbours[3], &kWest)) {
                    BlendTextureAtPosition(&kPosition, ppNeighbours);
                }
            }
        }
    }
}
