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
    LAND_SQUARE_FIELDS = 16,       // along a side of a square
    LAND_SQUARE_SIDE = LAND_SQUARE_FIELDS + 1,
    LAND_SQUARE_VERTICES = LAND_SQUARE_SIDE * LAND_SQUARE_SIDE,
    LAND_SHAPE_FIELDS = 4,         // along a side of a shape
    LAND_SHAPE_SIDE = LAND_SHAPE_FIELDS + 1,
    LAND_SHAPE_VERTICES = LAND_SHAPE_SIDE * LAND_SHAPE_SIDE,
    LAND_FIELD_INDICES = 6,        // two triangles
    LAND_CELL_SIDE = 4 * LAND_SQUARE_FIELDS + 1,
    LAND_CELL_VERTICES = LAND_CELL_SIDE * LAND_CELL_SIDE,
    LAND_MAP_SIDE = 9,             // of the heights for the world map
    LAND_HEIGHT_UNIT = 8           // the record keeps heights in steps of this
};

// The heights of a whole cell in its record: each vertex as the difference to
// the one before it, the first of a row to the first of the row below.
struct LandHeightRecord {
    float m_fFirst;
    signed char m_acDifferences[LAND_CELL_VERTICES];
};

// A vertex colour in the record.
struct LandColorRecord {
    unsigned char m_ucRed;
    unsigned char m_ucGreen;
    unsigned char m_ucBlue;
};

// Where a vertex of a square is in its shapes.
struct LandShapeVertex {
    signed char m_cShape;
    signed char m_cVertex;
};

const int LAND_TEXTURE_FLAGS = 500;

// Marks the textures that a walk over the squares has met, by index.
extern bool g_abLandTextureSeen[LAND_TEXTURE_FLAGS];                  // 0x007ca9e0

extern LandShapeVertex g_akLandShapeVertices[LAND_SQUARE_VERTICES];   // 0x007cabd8
extern unsigned short* g_apusLandSquareVertices[LAND_SHAPES];         // 0x007cae30: the other way round, 25 for each shape
extern unsigned short* g_pusLandSquareIndices;                        // 0x007caf28: the triangles of a square
extern unsigned short* g_pusLandShapeIndices;                         // 0x007caf2c: and of a shape
extern TexturePoint* g_pLandSquareTexture;                            // 0x007caf30: the texture repeats every shape
extern TexturePoint* g_pLandShapeTexture;                             // 0x007caf34
extern PackedColor* g_pDefaultLandColors;                             // 0x007caf38: white
extern NiPoint3* g_pDefaultLandVertices;                              // 0x007caf3c: flat, below the sea
extern NiPoint3* g_pDefaultLandNormals;                               // 0x007caf40: straight up
extern bool g_bLandGeometryCreated;                                   // 0x007caf44
extern int g_iLandscapeCount;                                         // 0x007caf48: the above goes with the last one
extern LandTexture* g_pDefaultLandTexture;                            // 0x007caf4c
extern PackedColor* g_pDefaultLandShapeColors;                        // 0x007caf50: black, one shape

void CreateLandGeometry();                                            // 0x004ca3c0
// The arrays of a whole cell, one for each square, filled with the above.
void CreateDefaultSquares(Short3** ppVertices, SignedByte3** ppNormals, PackedColor** ppColors);   // 0x004cbc50
// The same for arrays that exist.
void ResetSquares(Short3** ppVertices, SignedByte3** ppNormals, PackedColor** ppColors);           // 0x004cbdf0

#endif // GAME_LANDSCAPE_GEOMETRY_H
