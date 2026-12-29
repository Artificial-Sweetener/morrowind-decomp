// Landscape: letting go of the textures of its squares.
#include <string.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/land_texture.h>
#include <game/landscape_geometry.h>

const int LAND_TEXTURE_FLAGS = 500;

extern bool g_abLandTextureSeen[LAND_TEXTURE_FLAGS];    // 0x007ca9e0: by index; working name

// Forgets the uses that only the texture itself still knows of.
static inline void RemoveUnusedUsers(LandTexture* pTexture) {
    for (IteratedList::Node* pNode = pTexture->m_pUsers->GetFirst(); pNode; pNode = pTexture->m_pUsers->GetNext()) {
        LandTextureUser* pUser = (LandTextureUser*)pNode->m_pData;
        if (pUser->m_spProperty->m_uiRefCount == 1) {
            pTexture->m_pUsers->RemoveNode(pNode);
            pUser->m_spProperty = 0;
            delete pUser;
        }
    }
}

// NOT MATCHING YET (0x004cdee0): 536 bytes against 511. The original calls
// ~NiPointer for a deleted user in both loops, and DecRefCount in the second;
// ours inlines them. Tried the loop as a function, a member and written out,
// TextureReference for the property, and accessors for the list and the count.
void Landscape::ReleaseTextures() {   // 0x004cdee0
    IteratedList kTextures;
    memset(g_abLandTextureSeen, 0, sizeof(g_abLandTextureSeen));
    if (m_uiDataFlags & 4) {
        IteratedList* pLandTextures = g_pDataHandler->m_pNonDynamicData->m_pLandTextures;
        if (!pLandTextures->GetCount()) return;
        for (int i = 0; i < LAND_SQUARES; i++) {
            for (int j = 0; j < LAND_SHAPES; j++) {
                if (m_aasTextures[i][j] >= LAND_TEXTURE_FLAGS || (m_aasTextures[i][j] != -1 && !g_abLandTextureSeen[m_aasTextures[i][j]])) {
                    g_abLandTextureSeen[m_aasTextures[i][j]] = true;
                    LandTexture* pTexture = (LandTexture*)pLandTextures->GetAt(m_aasTextures[i][j])->m_pData;
                    RemoveUnusedUsers(pTexture);
                    kTextures.AddTail(pTexture);
                }
            }
        }
    }
    RemoveUnusedUsers(g_pDefaultLandTexture);
    for (IteratedList::Node* pNode = kTextures.GetFirst(); pNode; pNode = kTextures.GetNext()) {
        ((LandTexture*)pNode->m_pData)->UnloadTexture();
    }
    g_pDefaultLandTexture->UnloadTexture();
}
