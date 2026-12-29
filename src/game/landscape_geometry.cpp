// The arrays that every landscape shares.
#include <string.h>
#include <game/land_texture.h>
#include <game/landscape_geometry.h>

#define FIELD_SIZE 128.0f
#define HALF_SQUARE_SIZE 1024.0f
#define SEA_FLOOR -2048.0f
#define TEXTURE_PER_FIELD 0.25f

// Every other field is split along the other diagonal.
//
// NOT MATCHING YET (0x004ca3c0): 24 of 1531 bytes, all stack slots. The outer
// counters use [ebp-0x14] in the original. With iColumn in place of iShape only
// the ones of the two index loops are left (4 bytes). Tried: every way to share
// the outer counters, the inner ones and iNext between the loops.
void CreateLandGeometry() {   // 0x004ca3c0
    int iRow;
    int iColumn;
    g_pDefaultLandShapeColors = new PackedColor[LAND_SHAPE_VERTICES];
    g_pDefaultLandTexture = new LandTexture;
    strncpy(g_pDefaultLandTexture->m_szFilename, "_land_default.tga", sizeof(g_pDefaultLandTexture->m_szFilename));

    g_pusLandSquareIndices = new unsigned short[LAND_SQUARE_FIELDS * LAND_SQUARE_FIELDS * LAND_FIELD_INDICES];
    int iNext = 0;
    for (iRow = 0; iRow < LAND_SQUARE_FIELDS; iRow++) {
        for (iColumn = 0; iColumn < LAND_SQUARE_FIELDS; iColumn++) {
            if (iColumn % 2 ^ iRow % 2) {
                g_pusLandSquareIndices[iNext++] = (iRow + 1) * LAND_SQUARE_SIDE + iColumn;
                g_pusLandSquareIndices[iNext++] = iRow * LAND_SQUARE_SIDE + iColumn;
                g_pusLandSquareIndices[iNext++] = iRow * LAND_SQUARE_SIDE + iColumn + 1;
                g_pusLandSquareIndices[iNext++] = iRow * LAND_SQUARE_SIDE + iColumn + 1;
                g_pusLandSquareIndices[iNext++] = iRow * LAND_SQUARE_SIDE + iColumn + LAND_SQUARE_SIDE + 1;
                g_pusLandSquareIndices[iNext++] = (iRow + 1) * LAND_SQUARE_SIDE + iColumn;
            } else {
                g_pusLandSquareIndices[iNext++] = iRow * LAND_SQUARE_SIDE + iColumn + LAND_SQUARE_SIDE + 1;
                g_pusLandSquareIndices[iNext++] = (iRow + 1) * LAND_SQUARE_SIDE + iColumn;
                g_pusLandSquareIndices[iNext++] = iRow * LAND_SQUARE_SIDE + iColumn;
                g_pusLandSquareIndices[iNext++] = iRow * LAND_SQUARE_SIDE + iColumn;
                g_pusLandSquareIndices[iNext++] = iRow * LAND_SQUARE_SIDE + iColumn + 1;
                g_pusLandSquareIndices[iNext++] = iRow * LAND_SQUARE_SIDE + iColumn + LAND_SQUARE_SIDE + 1;
            }
        }
    }
    g_pusLandShapeIndices = new unsigned short[LAND_SHAPE_FIELDS * LAND_SHAPE_FIELDS * LAND_FIELD_INDICES];
    iNext = 0;
    for (iRow = 0; iRow < LAND_SHAPE_FIELDS; iRow++) {
        for (iColumn = 0; iColumn < LAND_SHAPE_FIELDS; iColumn++) {
            if (iColumn % 2 ^ iRow % 2) {
                g_pusLandShapeIndices[iNext++] = (iRow + 1) * LAND_SHAPE_SIDE + iColumn;
                g_pusLandShapeIndices[iNext++] = iRow * LAND_SHAPE_SIDE + iColumn;
                g_pusLandShapeIndices[iNext++] = iRow * LAND_SHAPE_SIDE + iColumn + 1;
                g_pusLandShapeIndices[iNext++] = iRow * LAND_SHAPE_SIDE + iColumn + 1;
                g_pusLandShapeIndices[iNext++] = iRow * LAND_SHAPE_SIDE + iColumn + LAND_SHAPE_SIDE + 1;
                g_pusLandShapeIndices[iNext++] = (iRow + 1) * LAND_SHAPE_SIDE + iColumn;
            } else {
                g_pusLandShapeIndices[iNext++] = iRow * LAND_SHAPE_SIDE + iColumn + LAND_SHAPE_SIDE + 1;
                g_pusLandShapeIndices[iNext++] = (iRow + 1) * LAND_SHAPE_SIDE + iColumn;
                g_pusLandShapeIndices[iNext++] = iRow * LAND_SHAPE_SIDE + iColumn;
                g_pusLandShapeIndices[iNext++] = iRow * LAND_SHAPE_SIDE + iColumn;
                g_pusLandShapeIndices[iNext++] = iRow * LAND_SHAPE_SIDE + iColumn + 1;
                g_pusLandShapeIndices[iNext++] = iRow * LAND_SHAPE_SIDE + iColumn + LAND_SHAPE_SIDE + 1;
            }
        }
    }

    g_pLandSquareTexture = new TexturePoint[LAND_SQUARE_VERTICES];
    iNext = 0;
    for (iRow = 0; iRow < LAND_SQUARE_SIDE; iRow++) {
        float fV = iRow * TEXTURE_PER_FIELD;
        for (iColumn = 0; iColumn < LAND_SQUARE_SIDE; iColumn++) {
            TexturePoint* pPoint = &g_pLandSquareTexture[iNext++];
            pPoint->m_fU = iColumn * TEXTURE_PER_FIELD;
            pPoint->m_fV = fV;
        }
    }
    g_pLandShapeTexture = new TexturePoint[LAND_SHAPE_VERTICES];
    iNext = 0;
    for (iRow = 0; iRow < LAND_SHAPE_SIDE; iRow++) {
        float fV = iRow * TEXTURE_PER_FIELD;
        for (iColumn = 0; iColumn < LAND_SHAPE_SIDE; iColumn++) {
            TexturePoint* pPoint = &g_pLandShapeTexture[iNext++];
            pPoint->m_fU = iColumn * TEXTURE_PER_FIELD;
            pPoint->m_fV = fV;
        }
    }

    g_pDefaultLandColors = new PackedColor[LAND_SQUARE_VERTICES];
    g_pDefaultLandNormals = new NiPoint3[LAND_SQUARE_VERTICES];
    iNext = 0;
    for (iRow = 0; iRow < LAND_SQUARE_SIDE; iRow++) {
        for (iColumn = 0; iColumn < LAND_SQUARE_SIDE; iColumn++) {
            g_pDefaultLandColors[iNext] = PackedColor(1.0f, 1.0f, 1.0f);
            g_pDefaultLandNormals[iNext] = NiPoint3(0.0f, 0.0f, 1.0f);
            iNext++;
        }
    }
    g_pDefaultLandVertices = new NiPoint3[LAND_SQUARE_VERTICES];
    iNext = 0;
    for (iRow = 0; iRow < LAND_SQUARE_SIDE; iRow++) {
        float fY = iRow * FIELD_SIZE - HALF_SQUARE_SIZE;
        for (iColumn = 0; iColumn < LAND_SQUARE_SIDE; iColumn++) {
            NiPoint3* pVertex = &g_pDefaultLandVertices[iNext++];
            pVertex->x = iColumn * FIELD_SIZE - HALF_SQUARE_SIZE;
            pVertex->y = fY;
            pVertex->z = SEA_FLOOR;
        }
    }

    // Backwards, so that a vertex on an edge belongs to the first shape it is in.
    for (int iShape = LAND_SHAPES - 1; iShape >= 0; iShape--) {
        int iFirstY = iShape / 4 * LAND_SQUARE_SIDE * LAND_SHAPE_FIELDS;
        int iFirstX = iShape % 4 * LAND_SHAPE_FIELDS;
        g_apusLandSquareVertices[iShape] = new unsigned short[LAND_SHAPE_VERTICES];
        for (int i = 0; i < LAND_SHAPE_VERTICES; i++) {
            int iVertex = i / LAND_SHAPE_SIDE * LAND_SQUARE_SIDE + iFirstX + i % LAND_SHAPE_SIDE + iFirstY;
            g_apusLandSquareVertices[iShape][i] = iVertex;
            g_akLandShapeVertices[iVertex].m_cShape = iShape;
            g_akLandShapeVertices[iVertex].m_cVertex = i;
        }
    }
    g_bLandGeometryCreated = true;
}
