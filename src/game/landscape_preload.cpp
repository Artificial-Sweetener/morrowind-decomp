// Landscape: loading the texture files of its squares ahead of their use.
#include <stdio.h>
#include <string.h>
#include <game/asset_files.h>
#include <game/cell.h>
#include <game/landscape_geometry.h>
#include <game/string_buffer.h>
#include <game/texture.h>
#include <game/texture_file_map.h>

void Landscape::PreloadTextures() {   // 0x004cec60
    TextureFileMap* pTextures = GetTextureFiles();
    char* pcPath = g_kThreadSafeStringBuffer.Get();
    char* pcFound = g_kThreadSafeStringBuffer.GetSecondary();
    if (!pTextures) return;
    memset(g_abLandTextureSeen, 0, sizeof(g_abLandTextureSeen));
    for (int i = 0; i < LAND_SQUARES; i++) {
        for (int j = 0; j < LAND_SHAPES; j++) {
            if (m_aasTextures[i][j] >= LAND_TEXTURE_FLAGS || (m_aasTextures[i][j] != -1 && !g_abLandTextureSeen[m_aasTextures[i][j]])) {
                LandTexture* pTexture = (LandTexture*)g_pDataHandler->GetNonDynamicData()->GetLandTextures()->GetAt(m_aasTextures[i][j])->m_pData;
                CountedReference spTexture;
                sprintf(pcPath, g_szIconPathFormat, g_szTextures, pTexture->m_szFilename);
                if (!pTextures->GetAt(pcPath, spTexture) && ResolveAssetPath(pcPath, pcFound)) {
                    spTexture = CreateSourceTexture(pcFound, &g_kDefaultTexturePreferences);
                    pTextures->SetAt(pcPath, spTexture);
                }
                g_abLandTextureSeen[m_aasTextures[i][j]] = true;
            }
        }
    }
}
