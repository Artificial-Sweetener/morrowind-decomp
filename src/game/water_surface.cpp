// WaterController: the mesh and the tiles of the water's surface, and whether a
// shader can draw it.
#include <new>
#include <stdio.h>

#include <game/d3d8_view.h>
#include <game/debug.h>
#include <game/node_cast.h>
#include <game/node_properties.h>
#include <game/node_transform.h>
#include <game/screen_polygon.h>
#include <game/string_buffer.h>
#include <game/texture.h>
#include <game/water_controller.h>
#include <game/world_controller.h>

int ResolveAssetPath(const char* pcPath, char* pcFound);   // 0x0047a960

void WaterController::CreateSurfaceTiles() {
    unsigned int uiTiles = m_uiSurfaceTileCount * m_uiSurfaceTileCount;
    if (uiTiles) m_pSurfaceTiles = new NiPointer<NiAVObject>[uiTiles];
}

void WaterController::CreateWaterGeometryNV(NiNode* pParent, float fSize) {   // 0x0051deb0
    LogMessage("TRACE:   CreateWaterGeometryNV\n");
    if (m_pShader) {
        float fTileSize = (float)((unsigned int)fSize / m_uiSurfaceTileCount) * 2.0f;
        m_pShader->SetTiling(fSize, fTileSize);
    }
    char* pcName = g_kThreadSafeStringBuffer.Get();
    DeleteSurfaceTiles();
    CreateSurfaceTiles();
    if (m_pSurfaceTiles) {
        // The square goes from minus to plus its size, so tiles are two sizes apart.
        float fTileSize = (float)((unsigned int)fSize / m_uiSurfaceTileCount);
        float fStart = fTileSize - fSize;
        TriShapeData* pSquare = CreateSquare(fTileSize, 128, 2, false, false);
        fTileSize *= 2.0f;
        unsigned int uiIndex = 0;
        NiPoint3 kPosition;
        kPosition.y = fStart;
        if (m_pShader) {
            LogMessage("Setting water tile base point!\n");
            m_pShader->m_fTileOriginX = fStart;
            m_pShader->m_fTileOriginY = fStart;
        }
        for (unsigned int uiRow = 0; uiRow < m_uiSurfaceTileCount; uiRow++) {
            kPosition.x = fStart;
            for (unsigned int uiColumn = 0; uiColumn < m_uiSurfaceTileCount; uiColumn++) {
                TriShape* pTile = new TriShape(pSquare);
                if (pTile) {
                    m_pSurfaceTiles[uiIndex] = pTile;
                    sprintf(pcName, "Water %d,%d", uiColumn, uiRow);
                    NODE_PROPERTIES(pTile)->SetName(pcName);
                    kPosition.z = 0.0f;
                    NODE_TRANSFORM(pTile)->SetLocalPosition(kPosition);
                    pParent->AttachChild(pTile, true);
                    uiIndex++;
                    kPosition.x += fTileSize;
                }
            }
            kPosition.y += fTileSize;
        }
    }
}

void WaterController::CreateWaterGeometry(NiNode* pParent, float fSize) {   // 0x0051e240
    if (m_bUsePixelShader) {
        CreateWaterGeometryNV(pParent, fSize);
        char* pcName = g_kThreadSafeStringBuffer.Get();
        sprintf(pcName, "%s00.TGA", m_pcSurfaceTexturePath);
        ResolveAssetPath(pcName, pcName);
        Texture* pTexture = CreateSourceTexture(pcName, &g_kDefaultTexturePreferences);
        m_spTexturing = new TexturingProperty;
        m_spTexturing->SetBaseTexture(pTexture);
        m_spTexturing->SetBaseFilterMode(TextureMap::FILTER_BILINEAR_MIP_NEAREST);
        m_spTexturing->m_eApplyMode = TexturingProperty::APPLY_MODULATE;
        return;
    }
    char* pcName = g_kThreadSafeStringBuffer.Get();
    DeleteSurfaceTiles();
    CreateSurfaceTiles();
    if (m_pSurfaceTiles) {
        // The square goes from minus to plus its size, so tiles are two sizes apart.
        float fTileSize = (float)((unsigned int)fSize / m_uiSurfaceTileCount);
        float fStart = fTileSize - fSize;
        sprintf(pcName, "%s00.TGA", m_pcSurfaceTexturePath);
        ResolveAssetPath(pcName, pcName);
        Texture* pTexture = CreateSourceTexture(pcName, &g_kDefaultTexturePreferences);
        unsigned int uiTextureWidth = pTexture->GetWidth();
        TexturingProperty* pTexturing = new TexturingProperty;
        pTexturing->SetBaseTexture(pTexture);
        pTexturing->SetBaseFilterMode(TextureMap::FILTER_BILINEAR_MIP_NEAREST);
        pTexturing->m_eApplyMode = TexturingProperty::APPLY_MODULATE;
        m_spFlipController = new FlipController;
        m_spFlipController->SetTexture(pTexture, 0);
        unsigned int uiFound = 1;
        for (unsigned int uiFrame = 1; uiFrame < m_uiSurfaceFrameCount; uiFrame++) {
            sprintf(pcName, "%s%02d.TGA", m_pcSurfaceTexturePath, uiFrame);
            if (ResolveAssetPath(pcName, pcName)) {
                Texture* pFrame = CreateSourceTexture(pcName, &g_kDefaultTexturePreferences);
                if (pFrame) {
                    m_spFlipController->SetTexture(pFrame, uiFound);
                    uiFound++;
                }
            }
        }
        bool bMissing = m_uiSurfaceFrameCount > uiFound;
        m_uiSurfaceFrameCount = uiFound;
        m_spFlipController->SetTimingType(NodeController::TIMING_APP_INIT);
        m_spFlipController->SetCycleType(NodeController::CYCLE_LOOP);
        m_spFlipController->SetFirstTime(0.0f);
        m_spFlipController->SetTarget(pTexturing);
        unsigned int uiRepeats = (unsigned int)fTileSize / (m_uiTileTextureDivisor * uiTextureWidth);
        if (uiRepeats < 1) uiRepeats = 1;
        TriShapeData* pSquare = CreateSquare(fTileSize, uiTextureWidth, uiRepeats, true, false);
        fTileSize *= 2.0f;
        unsigned int uiIndex = 0;
        NiPoint3 kPosition;
        kPosition.y = fStart;
        for (unsigned int uiRow = 0; uiRow < m_uiSurfaceTileCount; uiRow++) {
            kPosition.x = fStart;
            for (unsigned int uiColumn = 0; uiColumn < m_uiSurfaceTileCount; uiColumn++) {
                TriShape* pTile = new TriShape(pSquare);
                if (pTile) {
                    m_pSurfaceTiles[uiIndex] = pTile;
                    sprintf(pcName, "Water %d,%d", uiColumn, uiRow);
                    NODE_PROPERTIES(pTile)->SetName(pcName);
                    kPosition.z = 0.0f;
                    NODE_TRANSFORM(pTile)->SetLocalPosition(kPosition);
                    NODE_PROPERTIES(pTile)->AttachProperty(pTexturing);
                    pParent->AttachChild(pTile, true);
                    uiIndex++;
                    kPosition.x += fTileSize;
                }
            }
            kPosition.y += fTileSize;
        }
        if (bMissing) ReportWarning("Water art assets don't match .ini settings.\r\n");
    }
}

// The exit stub of s_kUp (0x0051d750) is listed with this function in units.json.
TriShapeData* WaterController::CreateSquare(float fSize, unsigned int uiTextureWidth, unsigned int uiRepeats, bool bNormals, bool bColors) {   // 0x0051d470
    NiPoint3* pVertices = new NiPoint3[4];
    if (!pVertices) return 0;
    pVertices[0] = NiPoint3(fSize, fSize, 0.0f);
    pVertices[1] = NiPoint3(-fSize, fSize, 0.0f);
    pVertices[2] = NiPoint3(-fSize, -fSize, 0.0f);
    pVertices[3] = NiPoint3(fSize, -fSize, 0.0f);
    static NiPoint3 s_kUp(0.0f, 0.0f, 1.0f);
    TexturePoint* pTexture = new TexturePoint[4];
    if (!pTexture) {
        delete[] pVertices;
        return 0;
    }
    unsigned short* pusTriangles = new unsigned short[6];
    if (!pusTriangles) {
        delete[] pVertices;
        delete[] pTexture;
        return 0;
    }
    pusTriangles[0] = 0;
    pusTriangles[1] = 2;
    pusTriangles[2] = 1;
    pusTriangles[3] = 0;
    pusTriangles[4] = 3;
    pusTriangles[5] = 2;
    NiPoint3* pNormals = 0;
    if (bNormals) {
        pNormals = new NiPoint3[4];
        if (pNormals) {
            pNormals[0] = s_kUp;
            pNormals[1] = s_kUp;
            pNormals[2] = s_kUp;
            pNormals[3] = s_kUp;
        }
    }
    PackedColor* pColors = 0;
    if (bColors) {
        pColors = new PackedColor[4];
        if (pColors) {
            pColors[0] = PackedColor::BLACK;
            pColors[1] = PackedColor::BLACK;
            pColors[2] = PackedColor::BLACK;
            pColors[3] = PackedColor::BLACK;
        }
    }
    float fRepeats = 1.0f;
    if (uiRepeats != 1) fRepeats = (float)uiRepeats;
    pTexture[0].Set(fRepeats, fRepeats);
    pTexture[1].Set(0.0f, fRepeats);
    pTexture[2].Set(0.0f, 0.0f);
    pTexture[3].Set(fRepeats, 0.0f);
    TriShapeData* pData = new TriShapeData(4, pVertices, pNormals, pColors, pTexture, 2, pusTriangles, 0);
    if (!pData) {
        delete[] pVertices;
        delete[] pNormals;
        delete[] pTexture;
        delete[] pusTriangles;
        delete[] pColors;
    }
    return pData;
}

// The parts of a shader version, as Direct3D packs them.
#define SHADER_MAJOR(uiVersion) (((uiVersion) >> 8) & 0xFF)
#define SHADER_MINOR(uiVersion) ((uiVersion) & 0xFF)

static inline DX8RendererView* AsDX8Renderer(NiRenderer* pRenderer) {
    if (pRenderer) return (DX8RendererView*)(IsKindOf(pRenderer, &NiDX8Renderer::m_RTTI) ? pRenderer : 0);
    return 0;
}

bool WaterController::SupportsPixelShader(NiPointer<NiRenderer> spRenderer) {   // 0x0051db90
    D3DCapabilities kCaps;
    Direct3DDevice* pDevice = AsDX8Renderer(g_pWorldController->m_pRenderer)->m_pDevice;
    if (pDevice->GetDeviceCaps(&kCaps) != 0) return false;
    if (SHADER_MAJOR(kCaps.VertexShaderVersion) < 1) {
        LogMessage("Device does not support vertex shaders!");
        return false;
    }
    if (SHADER_MINOR(kCaps.VertexShaderVersion) < 1) {
        LogMessage("Device does not support 1.1 vertex shaders!");
        return false;
    }
    if (kCaps.MaxSimultaneousTextures < 4) {
        LogMessage("Device does not support 4 simultaneous textures!");
        return false;
    }
    if (SHADER_MAJOR(kCaps.PixelShaderVersion) < 1) {
        LogMessage("Device does not support pixel shaders!");
        return false;
    }
    if (SHADER_MINOR(kCaps.PixelShaderVersion) < 1) {
        LogMessage("Device does not support 1.1 pixel shaders!");
        return false;
    }
    if (kCaps.MaxTextureBlendStages < 8) {
        LogMessage("Device does not support 8 register combiners!");
        return false;
    }
    return true;
}
