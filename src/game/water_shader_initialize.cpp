// Water shader resources and simulation setup.
#include <stddef.h>
#include <unknwn.h>
#include <game/data_handler.h>
#include <game/node_cast.h>
#include <game/node_properties.h>
#include <game/pointer_assign.h>
#include <game/screen_polygon.h>
#include <game/water_controller.h>
#include <game/world_controller.h>
#include <ni/NiClasses.h>
#include <ni/NiRenderer.h>

struct WaterRendererView {
    char m_pad00[0x548];
    NiRenderState* m_pRenderState;   // +0x548
};

class WaterShaderRenderWindow : public NiRefObject {
public:
    WaterShaderRenderWindow(NiRenderer* pRenderer, WaterController* pWater);   // 0x00654420

    char m_pad08[0x2C20 - 0x08];
    Direct3DDevice* m_pDevice;   // +0x2C20
};
MW_ASSERT_SIZE(WaterShaderRenderWindow, 0x2C24);

class WaterSurfaceAttributesBase {
public:
    WaterSurfaceAttributesBase() {}
    virtual ~WaterSurfaceAttributesBase();
};

class WaterAttributeTexture : public NiPointer<NiRefObject> {
public:
    WaterAttributeTexture(NiRefObject* pObject);   // 0x0040a840
};
MW_ASSERT_SIZE(WaterAttributeTexture, 4);

class WaterSurfaceAttributes : public WaterSurfaceAttributesBase {
public:
    WaterSurfaceAttributes() : m_spWindow(0), m_spTexture(0), m_spReflectionTexture(0) {
        AssignPointer(m_spWindow, 0);
        AssignPointer(m_spTexture, 0);
        AssignPointer(m_spReflectionTexture, 0);
    }
    virtual ~WaterSurfaceAttributes();

    NiPointer<WaterShaderRenderWindow> m_spWindow;
    WaterAttributeTexture m_spTexture;
    WaterAttributeTexture m_spReflectionTexture;
};
MW_ASSERT_SIZE(WaterSurfaceAttributes, 0x10);

class WaterSurfaceProperty : public NiProperty {
public:
    WaterSurfaceProperty();   // 0x006dc800

    char m_pad08[0x18 - 0x08];
    WaterSurfaceAttributes* m_pAttributes;   // +0x18
};
MW_ASSERT_SIZE(WaterSurfaceProperty, 0x1C);

class WaterReflectionSurface : public WaterReflection {
public:
    WaterReflectionSurface();   // 0x00655fd0
    long Initialize(NiRenderer* pRenderer, int iSize);   // 0x006561c0

    char m_pad1A[2];
};
MW_ASSERT_SIZE(WaterReflectionSurface, 0x1C);

void* __cdecl AllocateAligned(unsigned int uiAlignment, unsigned int uiSize, const char* pcFile, int iLine);   // 0x00694550
void __cdecl FreeCoupler(void* pBlock);   // 0x006945f0
// Source-location label passed to the aligned allocator.
extern const char g_acWaterCouplerHeader[];   // 0x007be954

class WaterCouplerInit {
public:
    WaterCouplerInit();   // 0x0065f7a0
    static void* operator new(size_t uiSize, const char* pcFile, int iLine) {
        return AllocateAligned(16, uiSize, pcFile, iLine);
    }
    static void operator delete(void* pBlock, const char*, int) {
        FreeCoupler(pBlock);
    }

    virtual void Initialize(Direct3DDevice* pDevice, NiRenderState* pRenderState, WaterCouplerGrid* pGrid);

    char m_pad04[0xE8 - 4];
};
MW_ASSERT_SIZE(WaterCouplerInit, 0xE8);

bool __cdecl HasWaterRendererCapability();   // 0x00638330

static inline NiRenderer* AsWaterRenderer(NiRenderer* pRenderer) {
    if (pRenderer) return IsKindOf(pRenderer, &NiDX8Renderer::m_RTTI) ? pRenderer : 0;
    return 0;
}

long WaterShader::Initialize(WaterController* pWater, unsigned int uiTiles, unsigned int uiTextureDivisor, float fSize) {   // 0x0065bf80
    Release();
    m_pDataHandler = g_pDataHandler;
    m_pWorldController = g_pWorldController;
    unsigned int uiTime = g_pWorldController->m_uiSystemTimeMillis;
    WaterShaderTimers& rTimers = m_kTimers;
    rTimers.m_uiLastSurfaceUpdate = uiTime;
    rTimers.m_uiLastReflectionUpdate = uiTime;
    rTimers.m_uiLastRainRipple = uiTime;
    rTimers.m_uiUnknown10 = 0;
    rTimers.m_uiRainRemainder = 0;
    m_bUnknown88 = true;

    NiRenderer* pRenderer = AsWaterRenderer(g_pWorldController->m_pRenderer);
    m_spRenderer = pRenderer;
    m_spSurfaceProperty = new WaterSurfaceProperty;

    WaterSurfaceAttributes* pAttributes = new WaterSurfaceAttributes;
    m_pRenderWindow = new WaterShaderRenderWindow(pRenderer, pWater);
    if (pAttributes->m_spWindow.m_pObject != m_pRenderWindow) {
        AssignPointer(pAttributes->m_spWindow, m_pRenderWindow);
    }
    WaterSurfaceProperty* pSurfaceProperty = (WaterSurfaceProperty*)m_spSurfaceProperty.m_pObject;
    if (pAttributes != pSurfaceProperty->m_pAttributes) {
        delete pSurfaceProperty->m_pAttributes;
        pSurfaceProperty->m_pAttributes = pAttributes;
    }

    NiNode* pWaterNode = pWater->m_spWaterNode.m_pObject;
    NODE_PROPERTIES(pWaterNode)->m_kProperties.Add(m_spSurfaceProperty.m_pObject);
    pWaterNode->UpdateProperties();
    pWaterNode->Update(0.0f, true, true);

    m_fReflectionUpdateInterval = 2.0f;
    m_bRaining = false;
    m_iMaxRainRipplesPerFrame = 15;
    ReadSettings(&m_kSettings);

    WaterCouplerInit* pCoupler = new(g_acWaterCouplerHeader, 97) WaterCouplerInit;
    m_pCoupler = pCoupler;
    Direct3DDevice* pDevice = m_pRenderWindow->m_pDevice;
    m_pDevice = pDevice;
    ((IUnknown*)pDevice)->AddRef();

    int iResolution = m_kSettings.m_iResolution;
    m_kGrid.m_iResolution[2] = iResolution;
    m_kGrid.m_iResolution[3] = iResolution;
    m_kGrid.m_iResolution[0] = iResolution;
    m_kGrid.m_iResolution[1] = iResolution;
    int iTileCount = m_kSettings.m_iTileCount;
    m_kGrid.m_iTileCountX = iTileCount;
    m_kGrid.m_iTileCountY = iTileCount;
    m_kGrid.m_iStartTileX = 0;
    m_kGrid.m_iStartTileY = 0;
    unsigned int uiGridSize = (unsigned int)(int)fSize / uiTiles;
    m_kGrid.m_fTileStepX = m_kGrid.m_fTileStepY = (float)uiGridSize * 2.0f / iTileCount;

    WaterRendererView* pView = (WaterRendererView*)m_spRenderer.m_pObject;
    m_pRenderState = pView->m_pRenderState;
    if (!m_pRenderState) {
        LogMessage("NiRenderState is NULL! can't init TES3WaterNVLake!\n");
        return E_FAIL;
    }
    m_pCoupler->Initialize(pDevice, m_pRenderState, &m_kGrid);
    float fStepY = m_kGrid.m_fTileStepY;
    float fStepX = m_kGrid.m_fTileStepX;
    m_fUnknownDC = fStepX * fStepX * 5.0f + fStepY * fStepY * 5.0f;
    m_fUnknownE0 = m_fUnknownDC * 5.0f;
    PrepareTextures();

    WaterReflectionSurface* pReflection = new WaterReflectionSurface;
    m_pReflection = pReflection;
    long lResult = pReflection->Initialize(m_spRenderer.m_pObject, 128);
    SetSimulationParameter(26, 0.0f);
    m_uiUnknownColorFC = PackedColor(0.7f, 0.7f, 0.7f, 0.7f).m_uiColor;
    m_uiUnknownColor100 = PackedColor(0.01468f, 0.1051f, 0.16181f, 0.0f).m_uiColor;
    m_uiUnknownColor104 = PackedColor(0.6f, 0.6f, 1.0f, 1.0f).m_uiColor;
    ReadSettings(&m_kSettings);
    m_bRendererCapability = HasWaterRendererCapability();
    return lResult;
}
