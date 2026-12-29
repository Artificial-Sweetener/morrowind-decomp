// The packed arrays of a cell's land before its record is read.
#include <string.h>
#include <game/landscape_geometry.h>

void CreateDefaultSquares(Short3** ppVertices, SignedByte3** ppNormals, PackedColor** ppColors) {   // 0x004cbc50
    if (!g_bLandGeometryCreated) CreateLandGeometry();
    for (int i = 0; i < LAND_SQUARES; i++) {
        int j;
        ppVertices[i] = new Short3[LAND_SQUARE_VERTICES];
        for (j = 0; j < LAND_SQUARE_VERTICES; j++) ppVertices[i][j] = PackShortVector(g_pDefaultLandVertices[j]);
        ppNormals[i] = new SignedByte3[LAND_SQUARE_VERTICES];
        for (j = 0; j < LAND_SQUARE_VERTICES; j++) ppNormals[i][j] = PackByteVector(g_pDefaultLandNormals[j]);
        ppColors[i] = new PackedColor[LAND_SQUARE_VERTICES];
        memcpy(ppColors[i], g_pDefaultLandColors, LAND_SQUARE_VERTICES * sizeof(PackedColor));
    }
}

void ResetSquares(Short3** ppVertices, SignedByte3** ppNormals, PackedColor** ppColors) {   // 0x004cbdf0
    if (!g_bLandGeometryCreated) CreateLandGeometry();
    for (int i = 0; i < LAND_SQUARES; i++) {
        int j;
        for (j = 0; j < LAND_SQUARE_VERTICES; j++) ppVertices[i][j] = PackShortVector(g_pDefaultLandVertices[j]);
        for (j = 0; j < LAND_SQUARE_VERTICES; j++) ppNormals[i][j] = PackByteVector(g_pDefaultLandNormals[j]);
        memcpy(ppColors[i], g_pDefaultLandColors, LAND_SQUARE_VERTICES * sizeof(PackedColor));
    }
}
