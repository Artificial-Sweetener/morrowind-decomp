// Landscape: construction, destruction and the record.
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/land_texture.h>
#include <game/landscape_geometry.h>
#include <game/node_properties.h>
#include <game/node_transform.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/texture.h>
#include <game/util.h>
#include <game/world_map_image.h>
#include <ni/NiNode.h>

#define FIELD_SIZE 128.0f
#define HALF_SQUARE_SIZE 1024.0f
#define CELL_SIZE 8192

static inline int GetIndexInList(const LandTexture* pTexture) { return pTexture->m_iIndexInTexturesList; }

static inline int GetFileIndex(const LandTexture* pTexture) { return pTexture->m_iIndex; }

static inline MapTexture* GetMapTexture() { return (MapTexture*)(NiSourceTexture*)g_pDataHandler->m_pNonDynamicData->m_spMapTexture; }

static inline NiNode* GetLandscapeRoot() { return g_pDataHandler->m_pWorldLandscapeRoot; }

static inline void RemoveProperty(NiNode* pNode, NiProperty* pProperty) { NODE_PROPERTIES(pNode)->m_kProperties.Remove(pProperty); }

Landscape::Landscape() {   // 0x004c9ff0
    if (!g_bLandGeometryCreated) CreateLandGeometry();
    g_pDefaultLandTexture->LoadTexture();
    memset(&m_uiDataFlags, 0, sizeof(m_uiDataFlags));
    short* psTextures = m_aasTextures[0];
    memset(psTextures, -1, sizeof(m_aasTextures));
    m_kObjectType.m_iType = 'DNAL';
    m_spSceneNode = 0;
    m_apSquareNodes = 0;
    m_uiFileOffset = 0;
    m_apVertices = 0;
    m_apNormals = 0;
    m_apColors = 0;
    m_spBorders = 0;
    m_iGridX = 0;
    m_iGridY = 0;
    m_kHeightRange.m_fMin = FLT_MAX;
    m_kHeightRange.m_fMax = -FLT_MAX;
    if (g_iLandscapeCount == 0) {
        NODE_PROPERTIES(GetLandscapeRoot())->AttachProperty(g_pDefaultLandTexture->GetProperty(0));
        GetLandscapeRoot()->UpdateProperties();
        GetLandscapeRoot()->UpdateEffects();
    }
    g_iLandscapeCount++;
}

Landscape::~Landscape() {   // 0x004ca1a0
    ReleaseSceneNode();
    if (--g_iLandscapeCount == 0) {
        delete[] g_pusLandSquareIndices;
        delete[] g_pusLandShapeIndices;
        delete[] g_pLandSquareTexture;
        delete[] g_pLandShapeTexture;
        delete[] g_pDefaultLandColors;
        delete[] g_pDefaultLandVertices;
        delete[] g_pDefaultLandNormals;
        for (int i = 0; i < LAND_SHAPES; i++) delete[] g_apusLandSquareVertices[i];
        delete g_pDefaultLandTexture;
        g_bLandGeometryCreated = false;
        NiProperty* pProperty = GetLandscapeRoot()->GetProperty(PROPERTY_TEXTURING);
        while (pProperty) {
            RemoveProperty(GetLandscapeRoot(), pProperty);
            pProperty = GetLandscapeRoot()->GetProperty(PROPERTY_TEXTURING);
        }
        GetLandscapeRoot()->UpdateProperties();
        GetLandscapeRoot()->UpdateEffects();
        GetLandscapeRoot()->Update(0.0f, false, true);
        g_pDefaultLandTexture = 0;
        delete[] g_pDefaultLandShapeColors;
    }
}

bool Landscape::LoadObjectSpecific(TES3File* pFile) {   // 0x004cac10
    if (pFile->GetFirstSubrecord() != 'DNAL') return false;
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    unsigned int uiFlags = pFile->m_kCurrentFormHeader.m_uiFlags;
    m_uiObjectFlags = uiFlags;
    unsigned int uiOffset = pFile->m_uiFileOffsetNextForm;
    m_uiFileOffset = uiOffset;
    do {
        switch ((int)pFile->GetNextSubrecord()) {
        case 'VTNI': {
            int aiGrid[2];
            pFile->ReadChunkData(aiGrid, sizeof(aiGrid));
            m_iGridX = aiGrid[0];
            m_iGridY = aiGrid[1];
            break;
        }
        case 'ATAD':
            pFile->ReadChunkData(&m_uiDataFlags, 4);
            m_uiDataFlags &= LAND_SAVED_FLAGS;
            break;
        case 'MANW': {
            signed char acHeights[LAND_MAP_SIDE * LAND_MAP_SIDE];
            memset(acHeights, 0, sizeof(acHeights));
            if (pFile->GetChunkSize() == sizeof(acHeights)) pFile->ReadChunkData(acHeights, sizeof(acHeights));
            DrawOnWorldMap(acHeights, GetMapTexture()->m_pPixelData->GetPixels(0), GetMapTexture()->m_pPixelData->GetLevelSize(0));
            break;
        }
        case 'XETV':
            if (m_uiDataFlags & LAND_HAS_TEXTURES) {
                // One more than the index the texture has in this file; 0 for none.
                unsigned short ausTextures[LAND_SQUARES][LAND_SHAPES];
                pFile->ReadChunkData(ausTextures, 0);
                IteratedList* pLandTextures = g_pDataHandler->GetNonDynamicData()->GetLandTextures();
                IteratedList kFound;   // by that index
                for (int i = 0; i < LAND_SQUARES; i++) {
                    for (int j = 0; j < LAND_SHAPES; j++) {
                        int iIndex = ausTextures[i][j] - 1;
                        if (iIndex == -1) {
                            m_aasTextures[i][j] = iIndex;
                            continue;
                        }
                        if (iIndex < (int)kFound.GetCount()) {
                            IteratedList::Node* pNode = kFound.GetAt(iIndex);
                            if (pNode->m_pData) {
                                m_aasTextures[i][j] = GetIndexInList((LandTexture*)pNode->m_pData);
                                continue;
                            }
                            kFound.RemoveNode(pNode);
                        }
                        IteratedList::Node* pNode;
                        for (pNode = pLandTextures->GetFirst(); pNode; pNode = pLandTextures->GetNext()) {
                            LandTexture* pTexture = (LandTexture*)pNode->m_pData;
                            if (pTexture->m_iIndex == iIndex) {
                                m_aasTextures[i][j] = GetIndexInList(pTexture);
                                kFound.InsertAtPadded(pTexture, iIndex);
                                break;
                            }
                        }
                        if (!pNode) {
                            sprintf(pcBuffer, "Land (%i, %i) unable to load texture idx %i.", m_iGridX, m_iGridY, iIndex);
                            ReportWarning(pcBuffer);
                        }
                    }
                }
            }
            break;
        }
    } while (pFile->HasNextSubrecord());
    if (m_spSceneNode) {
        sprintf(pcBuffer, "LAND (%i, %i)", m_iGridX, m_iGridY);
        NODE_PROPERTIES(m_spSceneNode)->SetName(pcBuffer);
        NODE_TRANSFORM(m_spSceneNode)->SetLocalPosition(NiPoint3(m_iGridX * CELL_SIZE, m_iGridY * CELL_SIZE, 0.0f));
    }
    return true;
}

static inline void SetVertex(Short3* pVertices, int iVertex, Short3 kVertex) { pVertices[iVertex] = kVertex; }

bool Landscape::LoadSquares(Short3** ppVertices, SignedByte3** ppNormals, PackedColor** ppColors) {   // 0x004caf40
    if (m_uiDataFlags & LAND_HAS_SHAPES) return true;
    if (!m_uiFileOffset) return false;
    if (!(m_uiDataFlags & (LAND_HAS_HEIGHTS | LAND_HAS_COLORS | LAND_HAS_TEXTURES))) return true;
    // A file of its own: this may run in the background loading thread.
    TES3File* pSource = GetSourceMod();
    TES3File kFile(pSource->m_szPath, pSource->m_szFileName, 0);
    kFile.CollectActiveMods2(g_pDataHandler->GetNonDynamicData()->GetGameFiles(), false);
    if (!kFile.Reopen(0, false)) return false;
    if (!kFile.SetFilePointer(m_uiFileOffset)) {
        kFile.Close();
        return false;
    }
    if (kFile.GetFirstSubrecord() != 'DNAL') {
        kFile.Close();
        return false;
    }
    bool bHeights = false;
    bool bNormals = false;
    do {
        switch ((int)kFile.GetNextSubrecord()) {
        case 'TGHV':
            if (m_uiDataFlags & LAND_HAS_HEIGHTS) {
                LandHeightRecord kHeights;
                float afHeights[LAND_CELL_VERTICES];
                kFile.ReadChunkData(&kHeights, 0);
                float fHeight = kHeights.m_fFirst;
                for (int n = 0; n < LAND_CELL_VERTICES; n++) {
                    fHeight += kHeights.m_acDifferences[n];
                    afHeights[n] = fHeight;
                    if ((n + 1) % LAND_CELL_SIDE == 0) fHeight = afHeights[n + 1 - LAND_CELL_SIDE];
                }
                for (int i = 0; i < LAND_SQUARES; i++) {
                    int iFirst = (i / 4 * LAND_CELL_SIDE + i % 4) * LAND_SQUARE_FIELDS;
                    for (int j = 0; j < LAND_SQUARE_VERTICES; j++) {
                        int iColumn = j % LAND_SQUARE_SIDE;
                        int iRow = j / LAND_SQUARE_SIDE;
                        float fHeight = FloatToInt(afHeights[iColumn + iRow * LAND_CELL_SIDE + iFirst]) * LAND_HEIGHT_UNIT;
                        SetVertex(ppVertices[i], j, PackShortVector(Vector3(iColumn * FIELD_SIZE - HALF_SQUARE_SIZE, iRow * FIELD_SIZE - HALF_SQUARE_SIZE, fHeight)));
                    }
                }
                bHeights = true;
            }
            break;
        case 'RLCV':
            if (m_uiDataFlags & LAND_HAS_COLORS) {
                LandColorRecord akColors[LAND_CELL_VERTICES];
                kFile.ReadChunkData(akColors, 0);
                for (int i = 0; i < LAND_SQUARES; i++) {
                    int iFirst = (i / 4 * LAND_CELL_SIDE + i % 4) * LAND_SQUARE_FIELDS;
                    for (int j = 0; j < LAND_SQUARE_VERTICES; j++) {
                        int iVertex = iFirst + j / LAND_SQUARE_SIDE * LAND_CELL_SIDE + j % LAND_SQUARE_SIDE;
                        ppColors[i][j] = PackedColor(akColors[iVertex].m_ucRed * (1.0f / 255.0f), akColors[iVertex].m_ucGreen * (1.0f / 255.0f), akColors[iVertex].m_ucBlue * (1.0f / 255.0f), 1.0f);
                    }
                }
            }
            break;
        case 'LMNV':
            if (m_uiDataFlags & LAND_HAS_HEIGHTS) {
                SignedByte3 akNormals[LAND_CELL_VERTICES];
                kFile.ReadChunkData(akNormals, 0);
                for (int i = 0; i < LAND_SQUARES; i++) {
                    int iFirst = (i / 4 * LAND_CELL_SIDE + i % 4) * LAND_SQUARE_FIELDS;
                    for (int j = 0; j < LAND_SQUARE_VERTICES; j++) {
                        int iVertex = iFirst + j / LAND_SQUARE_SIDE * LAND_CELL_SIDE + j % LAND_SQUARE_SIDE;
                        ppNormals[i][j] = akNormals[iVertex];
                    }
                }
                bNormals = true;
            }
            break;
        }
    } while (kFile.HasNextSubrecord());
    if (bHeights && !bNormals) ReportWarning("Land for cell (%i, %i) in file '%s' does not contain Normal data.", m_iGridX, m_iGridY, kFile.m_szFileName);
    return true;
}

static inline NiPoint3 UnpackNormal(SignedByte3 kPacked) {
    float fX = kPacked.x;
    float fY = kPacked.y;
    float fZ = kPacked.z;
    return NiPoint3(fX * (1.0f / 127.0f), fY * (1.0f / 127.0f), fZ * (1.0f / 127.0f));
}

// A vertex on the far edge of a square is the first of the next square, and
// saved with that one.
static inline void MakeMapHeights(signed char* pcMapHeights, const int* piHeights) {
    if (!pcMapHeights || !piHeights) return;
    signed char* pcRow = pcMapHeights;
    for (int y = 0; y < LAND_MAP_SIDE; y++) {
        signed char* pcHeight = pcRow;
        for (int x = 0; x < LAND_MAP_SIDE; x++) {
            int iHeight = piHeights[y * 7 * LAND_CELL_SIDE + x * 7] >> 1;
            if (iHeight > 0) iHeight >>= 3;
            *pcHeight++ = ClampInt(iHeight, -128, 127);
        }
        pcRow = pcHeight;
    }
}

bool Landscape::SaveRecordSpecific(TES3File* pFile) {   // 0x004cb5e0
    if (!(m_uiDataFlags & (LAND_HAS_HEIGHTS | LAND_HAS_COLORS | LAND_HAS_TEXTURES))) return false;
    WriteFileHeader(pFile);
    int aiGrid[2];
    aiGrid[0] = m_iGridX;
    aiGrid[1] = m_iGridY;
    pFile->WriteChunkData('VTNI', aiGrid, sizeof(aiGrid));
    pFile->WriteChunkData('ATAD', &m_uiDataFlags, 4);
    int i;
    int j;
    int iSquareRow;
    int iSquareColumn;
    if (m_uiDataFlags & LAND_HAS_HEIGHTS) {
        int aiHeights[LAND_CELL_VERTICES];
        SignedByte3 akNormals[LAND_CELL_VERTICES];
        for (i = 0; i < LAND_SQUARES; i++) {
            iSquareRow = i / 4;
            iSquareColumn = i % 4;
            int iFirst = (iSquareColumn + iSquareRow * LAND_CELL_SIDE) * LAND_SQUARE_FIELDS;
            for (j = 0; j < LAND_SQUARE_VERTICES; j++) {
                int iRow = j / LAND_SQUARE_SIDE;
                int iColumn = j % LAND_SQUARE_SIDE;
                int iVertex = iColumn + iRow * LAND_CELL_SIDE + iFirst;
                int bOfNextSquare = 0;
                if (iRow == LAND_SQUARE_FIELDS) {
                    bOfNextSquare = 1;
                    if (iSquareRow == 3) bOfNextSquare = 0;
                }
                if (iColumn == LAND_SQUARE_FIELDS) {
                    bOfNextSquare = 1;
                    if (iSquareColumn == 3) bOfNextSquare = 0;
                }
                if (!bOfNextSquare) {
                    aiHeights[iVertex] = FloatToInt(m_apVertices[i][j].z) >> 3;
                    NiPoint3 kNormal = UnpackNormal(m_apNormals[i][j]);
                    float fLength = (float)((const Vector3*)&kNormal)->GetLength();
                    if (fLength > 0.000001f) {
                        float fInverse = 1.0f / fLength;
                        kNormal.x *= fInverse;
                        kNormal.y *= fInverse;
                        kNormal.z *= fInverse;
                    } else {
                        kNormal.x = 0.0f;
                        kNormal.y = 0.0f;
                        kNormal.z = 0.0f;
                    }
                    akNormals[iVertex] = PackByteVector(kNormal);
                }
            }
        }
        pFile->WriteChunkData('LMNV', akNormals, sizeof(akNormals));

        LandHeightRecord kHeights;
        kHeights.m_fFirst = aiHeights[0];
        int iPrevious = aiHeights[0];
        bool bTooSteep = false;
        for (i = 0; i < LAND_CELL_VERTICES; i++) {
            if (abs(aiHeights[i] - iPrevious) >= 128) {
                bTooSteep = true;
                if (aiHeights[i] > iPrevious) kHeights.m_acDifferences[i] = 127;
                else kHeights.m_acDifferences[i] = -127;
            } else {
                kHeights.m_acDifferences[i] = aiHeights[i] - iPrevious;
            }
            if ((i + 1) % LAND_CELL_SIDE == 0) iPrevious = aiHeights[i + 1 - LAND_CELL_SIDE];
            else if (!bTooSteep) iPrevious = aiHeights[i];
            else iPrevious += kHeights.m_acDifferences[i];
        }
        pFile->WriteChunkData('TGHV', &kHeights, sizeof(kHeights));
        if (bTooSteep) {
            char* pcBuffer = g_kThreadSafeStringBuffer.Get();
            sprintf(pcBuffer, "Error saving land height data for cell (%i, %i). Error correction attempted.\r\n", m_iGridX, m_iGridY);
            ReportWarning(pcBuffer);
        }

        signed char acMapHeights[LAND_MAP_SIDE * LAND_MAP_SIDE];
        MakeMapHeights(acMapHeights, aiHeights);
        pFile->WriteChunkData('MANW', acMapHeights, sizeof(acMapHeights));
    }
    if (m_uiDataFlags & LAND_HAS_COLORS) {
        LandColorRecord akColors[LAND_CELL_VERTICES];
        for (i = 0; i < LAND_SQUARES; i++) {
            iSquareRow = i / 4;
            iSquareColumn = i % 4;
            int iFirst = (iSquareColumn + iSquareRow * LAND_CELL_SIDE) * LAND_SQUARE_FIELDS;
            for (j = 0; j < LAND_SQUARE_VERTICES; j++) {
                int iRow = j / LAND_SQUARE_SIDE;
                int iColumn = j % LAND_SQUARE_SIDE;
                int iVertex = iColumn + iRow * LAND_CELL_SIDE + iFirst;
                int bOfNextSquare = 0;
                if (iRow == LAND_SQUARE_FIELDS) {
                    bOfNextSquare = 1;
                    if (iSquareRow == 3) bOfNextSquare = 0;
                }
                if (iColumn == LAND_SQUARE_FIELDS) {
                    bOfNextSquare = 1;
                    if (iSquareColumn == 3) bOfNextSquare = 0;
                }
                if (!bOfNextSquare) {
                    akColors[iVertex].m_ucRed = m_apColors[i][j].GetRed();
                    akColors[iVertex].m_ucGreen = m_apColors[i][j].GetGreen();
                    akColors[iVertex].m_ucBlue = m_apColors[i][j].GetBlue();
                }
            }
        }
        pFile->WriteChunkData('RLCV', akColors, sizeof(akColors));
    }
    if (m_uiDataFlags & LAND_HAS_TEXTURES) {
        short asTextures[LAND_SQUARES][LAND_SHAPES];
        bool bTextured = false;
        memset(asTextures, 0, sizeof(asTextures));
        IteratedList* pLandTextures = g_pDataHandler->m_pNonDynamicData->m_pLandTextures;
        for (i = 0; i < LAND_SQUARES; i++) {
            for (j = 0; j < LAND_SHAPES; j++) {
                if (m_aasTextures[i][j] != -1) {
                    IteratedList::Node* pNode = pLandTextures->GetAt(m_aasTextures[i][j]);
                    if (pNode) {
                        asTextures[i][j] = GetFileIndex((LandTexture*)pNode->m_pData) + 1;
                        bTextured = true;
                    }
                }
            }
        }
        if (bTextured) pFile->WriteChunkData('XETV', asTextures, sizeof(asTextures));
    }
    pFile->EndRecord();
    return true;
}

bool Landscape::HasData() {   // 0x004cbba0
    if (m_uiDataFlags & LAND_HAS_HEIGHTS) return true;
    if (m_uiDataFlags & LAND_HAS_TEXTURES) return true;
    if (m_uiDataFlags & LAND_HAS_COLORS) return true;
    return false;
}

bool Landscape::HasShapes() {   // 0x004cbbc0
    if (m_uiDataFlags & LAND_HAS_SHAPES) return true;
    return false;
}
