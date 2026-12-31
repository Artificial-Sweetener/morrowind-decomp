// SplashController's constructor: the models and textures of the blood.
#include <windows.h>
#include <stdio.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/iterated_list.h>
#include <game/mesh_data.h>
#include <game/node_properties.h>
#include <game/node_queries.h>
#include <game/splash_controller.h>
#include <game/render_properties.h>
#include <game/string_buffer.h>

extern char g_szEmptyString[];       // 0x007c6180
extern char g_szTextures[];          // 0x00775a58
extern char g_szIconPathFormat[];    // 0x00775a78

// A DataHandler method that data_handler.h leaves out: with one more name in that
// header VC6 allocates registers differently in BodyPart::CreateNode (0x004a1760).
class SourceTextureLoader {
public:
    // The texture of a file, shared with whoever else uses it. Working name.
    Texture* LoadSourceTexture(const char* pcPath);   // 0x0048db60
};

// TextureMapArray::SetAt and TexturingProperty::SetBaseTexture, all of it inline.
static inline void SetMap(TextureMapArray& kMaps, unsigned int uiIndex, TextureMap* const& rpMap) {
    if (uiIndex < kMaps.m_uiMaxSize) {
        if (uiIndex >= kMaps.m_uiSize) {
            kMaps.m_uiSize = uiIndex + 1;
            if (rpMap) kMaps.m_uiCount++;
        } else if (rpMap) {
            if (!kMaps.m_ppMaps[uiIndex]) kMaps.m_uiCount++;
        } else if (kMaps.m_ppMaps[uiIndex]) {
            kMaps.m_uiCount--;
        }
        kMaps.m_ppMaps[uiIndex] = rpMap;
    }
}

static inline void SetBaseTexture(TexturingProperty* pTexturing, Texture* pTexture) {
    TextureMap* pMap = pTexturing->GetMaps().m_ppMaps[TexturingProperty::MAP_BASE];
    if (!pMap) {
        pMap = new TextureMap;
        SetMap(pTexturing->GetMaps(), TexturingProperty::MAP_BASE, pMap);
    }
    pMap->m_spTexture = pTexture;
}

// The [Blood] section of Morrowind.ini names up to five models and eight
// textures.
SplashController::SplashController() {   // 0x0054b390
    m_iModelCount = 0;
    m_iTextureCount = 0;
    m_pSplashes = new IteratedList;
    char* pcKey = g_kThreadSafeStringBuffer.Get();
    char* pcFile = g_kThreadSafeStringBuffer.GetSecondary();
    int i;
    for (i = 0; i < 5; i++) {
        sprintf(pcKey, "Model %d", i);
        if (GetPrivateProfileStringA("Blood", pcKey, g_szEmptyString, pcFile, 0x200, ".\\Morrowind.ini")) {
            sprintf(pcKey, g_szIconPathFormat, "Meshes", pcFile);
            m_apModels[m_iModelCount] = g_pDataHandler->GetNonDynamicData()->GetMeshData()->LoadMesh(pcKey);
            m_afDurations[m_iModelCount] = GetKeyTimeRange(m_apModels[m_iModelCount], 0, 0);
            NODE_PROPERTIES(m_apModels[m_iModelCount])->SetName(pcKey);
            m_iModelCount++;
        } else if (i == 0) {
            ReportWarning("Add the \"[Blood] \" stuff to your Morrowind.ini file.\r\n");
        }
    }
    for (i = 0; i < 8; i++) {
        m_aspTextures[i] = 0;
        sprintf(pcKey, "Texture %d", i);
        if (GetPrivateProfileStringA("Blood", pcKey, g_szEmptyString, pcFile, 0x200, ".\\Morrowind.ini")) {
            sprintf(pcKey, g_szIconPathFormat, g_szTextures, pcFile);
            m_aspSourceTextures[m_iTextureCount] = (SourceTexture*)((SourceTextureLoader*)g_pDataHandler)->LoadSourceTexture(pcKey);
            m_aspTextures[m_iTextureCount] = new TexturingProperty;
            Texture* pTexture = m_aspSourceTextures[m_iTextureCount];
            SetBaseTexture((TexturingProperty*)(NiProperty*)m_aspTextures[m_iTextureCount], pTexture);
            m_iTextureCount++;
        }
    }
}
