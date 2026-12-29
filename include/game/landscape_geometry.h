// What every landscape shares: the vertices, normals and colours of a flat
// square, and which vertex of which shape each vertex of a square is. Working
// names throughout.
#ifndef GAME_LANDSCAPE_GEOMETRY_H
#define GAME_LANDSCAPE_GEOMETRY_H

#include <game/screen_polygon.h>
#include <game/vector3.h>
#include <ni/NiPoint3.h>

class LandTexture;

enum {
    LAND_SQUARES = 16,             // 4x4 in a cell
    LAND_SHAPES = 16,              // 4x4 in a square
    LAND_SQUARE_VERTICES = 17 * 17
};

// Where a vertex of a square is in its shapes.
struct LandShapeVertex {
    signed char m_cShape;
    signed char m_cVertex;
};

extern LandShapeVertex g_akLandShapeVertices[LAND_SQUARE_VERTICES];   // 0x007cabd8
extern unsigned short* g_apusLandSquareVertices[LAND_SHAPES];         // 0x007cae30: the other way round, 25 for each shape
extern PackedColor* g_pDefaultLandColors;                             // 0x007caf38: white
extern NiPoint3* g_pDefaultLandVertices;                              // 0x007caf3c: flat, below the sea
extern NiPoint3* g_pDefaultLandNormals;                               // 0x007caf40: straight up
extern bool g_bLandGeometryCreated;                                   // 0x007caf44
extern LandTexture* g_pDefaultLandTexture;                            // 0x007caf4c

void CreateLandGeometry();                                            // 0x004ca3c0
// The arrays of a whole cell, one for each square, filled with the above.
void CreateDefaultSquares(Short3** ppVertices, SignedByte3** ppNormals, PackedColor** ppColors);   // 0x004cbc50
// The same for arrays that exist.
void ResetSquares(Short3** ppVertices, SignedByte3** ppNormals, PackedColor** ppColors);           // 0x004cbdf0

#endif // GAME_LANDSCAPE_GEOMETRY_H
