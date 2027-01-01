// Game startup connects the renderer, cameras, and scene graph.
#include <stdio.h>
#include <windows.h>
#include <game/affected_light.h>
#include <game/ai_position.h>
#include <game/audio_controller.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/empty_node.h>
#include <game/game.h>
#include <game/global_variable.h>
#include <game/input_controller.h>
#include <game/magic_instance.h>
#include <game/mob_manager.h>
#include <game/projectile_manager.h>
#include <game/mesh_data.h>
#include <game/mouse_controller.h>
#include <game/node_cast.h>
#include <game/node_properties.h>
#include <game/node_transform.h>
#include <game/program_flow.h>
#include <game/point_argument.h>
#include <game/pointer_assign.h>
#include <game/render_target.h>
#include <game/screen_polygon.h>
#include <game/shadow_manager.h>
#include <game/stream.h>
#include <game/string_buffer.h>
#include <game/texture_file_map.h>
#include <game/tri_shape.h>
#include <game/ui.h>
#include <game/vfx_manager.h>
#include <game/weather_controller.h>
#include <game/world_controller.h>
#include <ni/NiCamera.h>
#include <ni/NiClasses.h>
#include <ni/NiLight.h>

MW_ASSERT_OFFSET(Game, m_pWorldRoot, 0x9C);
MW_ASSERT_OFFSET(Game, m_pActivationLight, 0xB4);
MW_ASSERT_OFFSET(Game, m_bInitialized, 0x10C);

// The animation-aware scene root (NiBSAnimationManager).
class AnimatedSceneRoot : public EmptyNode {
public:
    AnimatedSceneRoot();   // 0x006ee1d0
    char m_padB0[0x18];
};
MW_ASSERT_SIZE(AnimatedSceneRoot, 0xC8);

class StartupRenderTarget : public WorldControllerRenderTarget {
public:
    void InitializeTarget(const RenderView* pView, int iSize, bool bMap);   // 0x0042d4f0
};

struct StartupPosition {
    StartupPosition(const StartupPosition& kPosition) : x(kPosition.x), y(kPosition.y), z(kPosition.z) {}
    float x, y, z;
};

class StartupWeather : public WeatherController {
public:
    StartupWeather(int iOptions);   // 0x00439f60
    void SetSkyDomePosition(StartupPosition kPosition);
};
MW_ASSERT_SIZE(StartupWeather, 0x1F0);

void __cdecl InitPlatformOptions();   // 0x0047cc90
extern int g_iInitializingScene;   // 0x007dea4c

// The early scene setup uses the out-of-line copies of these pointer operations.
class EarlyPropertyPointer : public NiPointer<NiProperty> {
public:
    EarlyPropertyPointer(NiProperty* pProperty);   // 0x0040a840
};

class EarlyPropertyList {
public:
    void Add(EarlyPropertyPointer spProperty);   // 0x00405840
};

static inline void AttachEarlyProperty(NodeProperties* pNode, NiProperty* pProperty) {
    ((EarlyPropertyList*)&pNode->m_kProperties)->Add(pProperty);
}

class EarlySceneReference {
public:
    void Release();   // 0x00404630
};

template <class T> class EarlyScenePointer {
public:
    ~EarlyScenePointer() {
        if (m_pObject) ((EarlySceneReference*)m_pObject)->Release();
    }
    operator T*() const { return m_pObject; }
    T* m_pObject;
};

class EarlyCameraData : public WorldControllerRenderCamera::CameraData {
public:
    EarlyScenePointer<NiCamera> GetCamera();   // 0x00430f70
};

class EarlyVfxManager : public VFXManager {
public:
    EarlyScenePointer<NiNode> GetRoot();   // 0x00439790
};

template <class T, class U>
static inline void ReplaceEarlySceneObject(T*& pStored, U* pObject) {
    if (pStored != pObject) {
        if (pStored) ((EarlySceneReference*)pStored)->Release();
        pStored = pObject;
        if (pObject) pObject->IncRefCount();
    }
}

class StartupKindOfObject : public NiAVObject {
public:
    bool IsKindOf(const NiRTTI* pRTTI) const;   // 0x004113d0
};

class StartupAmbientLight : public NiLight {
public:
    StartupAmbientLight();   // 0x006d0520
};

class StartupFlagProperty : public PropertyBase {
public:
    StartupFlagProperty();   // 0x00405990
    void SetFlag(bool bSet, unsigned char ucBit);   // 0x00405960
    void SetField(int iValue, int iMask, unsigned short usShift);   // 0x00408a10

    unsigned short m_usFlags;
};

class StartupDepth : public StartupFlagProperty {
public:
    StartupDepth() {
        SetTesting(false);
        SetWriting(false);
        m_eTestFunction = ZBufferProperty::TEST_LESS_EQUAL;
    }
    virtual ~StartupDepth();
    void SetTesting(bool bSet) { SetFlag(bSet, 0); }
    void SetWriting(bool bSet) { SetFlag(bSet, 1); }
    ZBufferProperty::TestFunction m_eTestFunction;
};

class StartupVertexColor : public StartupFlagProperty {
public:
    StartupVertexColor() {
        m_eSourceMode = VertexColorProperty::SOURCE_IGNORE;
        m_eLightingMode = VertexColorProperty::LIGHTING_ALL;
    }
    virtual ~StartupVertexColor();
    void SetSourceMode(VertexColorProperty::SourceMode eMode) { m_eSourceMode = eMode; }
    void SetLightingMode(VertexColorProperty::LightingMode eMode) { m_eLightingMode = eMode; }
    VertexColorProperty::SourceMode m_eSourceMode;
    VertexColorProperty::LightingMode m_eLightingMode;
};

class StartupMenuAlpha : public FlagProperty {
public:
    StartupMenuAlpha() {
        StartupFlagProperty& rFlags = *(StartupFlagProperty*)this;
        rFlags.SetFlag(false, 0);
        rFlags.SetField(AlphaProperty::BLEND_SRC_ALPHA, 0xf, 1);
        rFlags.SetField(AlphaProperty::BLEND_INV_SRC_ALPHA, 0xf, 5);
        rFlags.SetFlag(false, 9);
        rFlags.SetField(AlphaProperty::TEST_ALWAYS, 7, 10);
        m_ucTestReference = 0;
    }
    virtual ~StartupMenuAlpha();
    unsigned char m_ucTestReference;
};

class StartupFog : public StartupFlagProperty {
public:
    StartupFog() : m_kColor(0.0f, 0.0f, 0.0f, 0.0f) {
        SetFlag(false, 1);
        m_fDensity = 1.0f;
        SetField(0, 3, 3);
        m_kColor = PackedColor(0.0f, 0.0f, 0.0f, 1.0f);
    }
    virtual ~StartupFog();
    float m_fDensity;
    PackedColor m_kColor;
};
MW_ASSERT_SIZE(StartupFog, 0x20);

class StartupWireframe : public StartupFlagProperty {
public:
    StartupWireframe() { SetFlag(false, 0); }
    virtual ~StartupWireframe();
};
MW_ASSERT_SIZE(StartupWireframe, 0x18);

static inline void ResetSceneTransform(NiNode* pNode) {
    CopyPoint(&NODE_TRANSFORM(pNode)->m_kLocalPosition, &NiPoint3::ZERO);
    NODE_TRANSFORM(pNode)->SetLocalRotation(g_kIdentityMatrix);
}

struct StartupColor {
    StartupColor(float fRed, float fGreen, float fBlue);   // 0x004057e0
    StartupColor(const StartupColor& kColor) : m_fRed(kColor.m_fRed), m_fGreen(kColor.m_fGreen), m_fBlue(kColor.m_fBlue) {}
    float m_fRed, m_fGreen, m_fBlue;
};

class StartupGame : public Game {
public:
    bool InitializeRenderer(void* hParent, StartupColor kBackground, const char* pcName);   // 0x00429780
    void FUN_00419670();
    void FUN_00419c00();
    void FUN_0041a070();
};

class StartupMap {
public:
    void FUN_0041dca0();
};

class StartupDataHandler : public DataHandler {
public:
    void FUN_00487bb0(NiNode* pDebugRoot);
};

class StartupCamera : public WorldControllerRenderCamera {
public:
    NiNode* GetCameraRoot();   // 0x004195d0
};

class StartupNode : public NiNode {
public:
    const StartupPosition& GetSkyPosition();   // 0x004195e0
};

class StartupMoviePlayer : public MoviePlayer {
public:
    virtual void Slot18();
    virtual void Slot1C(bool bAtSplash);
};

void __cdecl SetTexturePath(const char* pcPath);   // 0x006c4b30
bool __cdecl HasWaterRendererCapability();        // 0x00638330
extern char g_acStreamError[];                     // 0x007ddd58
extern const NiPoint3 g_kPaletteWhite;             // 0x007de818
extern const NiPoint3 g_kPaletteBlack;             // 0x007de804

// These members are smart pointers in the original; the class headers declare them raw.
template <class T> static inline NiPointer<T>& AsPointer(T*& pMember) { return (NiPointer<T>&)pMember; }

static inline int GetScreenWidth(const Game* pGame) { return pGame->m_iScreenWidth; }
static inline int GetScreenHeight(const Game* pGame) { return pGame->m_iScreenHeight; }
static inline bool IsFullscreen(const Game* pGame) { return pGame->m_bFullscreen; }

static inline void SetWorldFullscreen(WorldController* pWorld, bool bFullscreen) {
    pWorld->m_abFlagUnknownDC[3] = bFullscreen;
}

static inline void SetFarPlaneDistance(WorldControllerRenderCamera::CameraData& rCamera, float fDistance) {
    rCamera.m_fFarPlaneDistance = fDistance;
    rCamera.UpdateFrustum();
}

static inline void SetVolumeEffects(AudioController* pAudio, unsigned char ucVolume) { pAudio->m_ucVolumeEffects = ucVolume; }
static inline void SetVolumeVoice(AudioController* pAudio, unsigned char ucVolume) { pAudio->m_ucVolumeVoice = ucVolume; }
static inline void SetVolumeFootsteps(AudioController* pAudio, unsigned char ucVolume) { pAudio->m_ucVolumeFootsteps = ucVolume; }

static inline void SetMovieAtSplash(LoadScreenManager* pScreen, bool bAtSplash) {
    if (pScreen->m_pMovie) ((StartupMoviePlayer*)pScreen->m_pMovie)->Slot1C(bAtSplash);
}

static inline void SetAmbient(MaterialProperty* pMaterial, const NiPoint3& kColor) {
    pMaterial->m_kAmbient = kColor;
    ((StartupFlagProperty*)pMaterial)->SetFlag(true, 0);
}

static inline void SetDiffuse(MaterialProperty* pMaterial, const NiPoint3& kColor) {
    pMaterial->m_kDiffuse = kColor;
    ((StartupFlagProperty*)pMaterial)->SetFlag(true, 0);
}

static inline void SetEmittance(MaterialProperty* pMaterial, const NiPoint3& kColor) {
    pMaterial->m_kEmittance = kColor;
    ((StartupFlagProperty*)pMaterial)->SetFlag(true, 0);
}

static inline void SetAmbientColor(NiLight* pLight, float fRed, float fGreen, float fBlue) {
    NiColor& rColor = pLight->m_kAmbient;
    rColor.r = fRed;
    rColor.g = fGreen;
    rColor.b = fBlue;
    pLight->m_uiRevisionID++;
}

static inline void SetVfxRoot(VFXManager* pManager, NiNode* pRoot) { AssignPointer(pManager->m_spRoot, pRoot); }
static inline void SetVfxLight(VFXManager* pManager, NiLight* pLight) { AssignPointer(pManager->m_spUnknown10, pLight); }

static inline TriShape* AsTriShape(NiRefObject* pObject) {
    return pObject ? (((StartupKindOfObject*)pObject)->IsKindOf(&NiTriShape::m_RTTI) ? (TriShape*)pObject : 0) : 0;
}

static inline void SetLocalPosition(NodeTransform* pTransform, const NiPoint3& kPosition) {
    CopyPoint(&pTransform->m_kLocalPosition, &kPosition);
}

static inline void PlaceAtDistance(NiNode* pNode, float fDistance) {
    NodeTransform* pTransform = NODE_TRANSFORM(pNode);
    pTransform->m_kLocalPosition.x = 0.0f;
    pTransform->m_kLocalPosition.y = fDistance;
    pTransform->m_kLocalPosition.z = 0.0f;
}

static inline StartupRenderTarget* CharacterTarget() {
    return (StartupRenderTarget*)g_pWorldController->m_aCharacterRenderTarget;
}

static inline StartupRenderTarget* MapTarget() {
    return (StartupRenderTarget*)g_pWorldController->m_aMapRenderTargetHead;
}

bool Game::Initialize() {   // 0x00417880
    char* pcWorkBuffer = g_kThreadSafeStringBuffer.Get();
    LogProgramFlow("Initializing Main");
    if (!((StartupGame*)this)->InitializeRenderer(g_pWorldController->m_hWndParent, StartupColor(0.3f, 0.3f, 0.3f), "Morrowind")) return false;

    g_pWorldController->Initialize(IsFullscreen(this), GetScreenWidth(this));
    SetWorldFullscreen(g_pWorldController, IsFullscreen(this));
    g_iInitializingScene = 1;
    InitPlatformOptions();

    RenderView kView;
    kView.m_iHeight = GetScreenHeight(this);
    kView.m_iWidth = GetScreenWidth(this);
    kView.m_bCreateCamera = true;
    kView.m_pRenderer = g_pWorldController->m_pRenderer;
    kView.m_pCamera = 0;
    g_pWorldController->m_pInputController->LoadBindings();
    kView.m_pSceneRoot = 0;
    g_pWorldController->m_kSplashscreenCamera.Initialize(&kView);
    NODE_PROPERTIES(g_pWorldController->m_kSplashscreenCamera.m_spRoot.m_pObject)->SetName("SplashScreen Scene Graph Root");
    NODE_PROPERTIES(g_pWorldController->m_kSplashscreenCamera.m_spCameraRoot.m_pObject)->SetName("SplashScreen Camera Root");

    kView.m_pSceneRoot = new AnimatedSceneRoot;
    g_pWorldController->m_kWorldCamera.Initialize(&kView);
    NODE_PROPERTIES(g_pWorldController->m_kWorldCamera.m_spRoot.m_pObject)->SetName("World Scene Graph Root");
    NODE_PROPERTIES(g_pWorldController->m_kWorldCamera.m_spCameraRoot.m_pObject)->SetName("World Camera Root");
    SetFarPlaneDistance(g_pWorldController->m_kWorldCamera.m_kCameraData, m_fRenderDistance);

    kView.m_pSceneRoot = new AnimatedSceneRoot;
    g_pWorldController->m_kArmCamera.Initialize(&kView);
    NODE_PROPERTIES(g_pWorldController->m_kArmCamera.m_spRoot.m_pObject)->SetName("Arm Scene Graph Root");
    NODE_PROPERTIES(g_pWorldController->m_kArmCamera.m_spCameraRoot.m_pObject)->SetName("Arm Camera Root");

    kView.m_pSceneRoot = 0;
    g_pWorldController->m_kMenuCamera.Initialize(&kView);
    NODE_PROPERTIES(g_pWorldController->m_kMenuCamera.m_spRoot.m_pObject)->SetName("Menu Scene Graph Root");
    NODE_PROPERTIES(g_pWorldController->m_kMenuCamera.m_spCameraRoot.m_pObject)->SetName("Menu Camera Root");

    NiPointer<StartupDepth> spMenuDepth(new StartupDepth);
    spMenuDepth->SetTesting(true);
    spMenuDepth->SetWriting(false);
    AttachEarlyProperty(NODE_PROPERTIES(g_pWorldController->m_kMenuCamera.m_spRoot.m_pObject), spMenuDepth.m_pObject);
    ReplaceEarlySceneObject(spMenuDepth.m_pObject, (StartupDepth*)0);
    if (!m_pLoadScreenManager) m_pLoadScreenManager = new LoadScreenManager;

    CharacterTarget()->InitializeTarget(&kView, 512, false);
    NODE_PROPERTIES(CharacterTarget()->m_spRoot.m_pObject)->SetName("Inventory Scene Graph Root");
    NODE_PROPERTIES(CharacterTarget()->m_spCameraRoot.m_pObject)->SetName("Inventory Camera Root");
    NODE_PROPERTIES((NiCamera*)((EarlyCameraData&)CharacterTarget()->m_kCameraData).GetCamera())->SetName("Inventory Camera");
    SetLocalPosition(NODE_TRANSFORM(CharacterTarget()->m_spCameraRoot.m_pObject), NiPoint3::ZERO);
    NODE_TRANSFORM(CharacterTarget()->m_spCameraRoot.m_pObject)->SetLocalRotation(g_kIdentityMatrix);
    DrawingCamera* pInventoryCamera = (DrawingCamera*)((EarlyCameraData&)CharacterTarget()->m_kCameraData).GetCamera().m_pObject;
    NiFrustum kInventoryFrustum = pInventoryCamera->GetViewFrustum();
    kInventoryFrustum.m_fLeft = -0.085f;
    kInventoryFrustum.m_fRight = 0.085f;
    kInventoryFrustum.m_fTop = 0.18f;
    kInventoryFrustum.m_fBottom = -0.17f;
    pInventoryCamera->SetViewFrustum(kInventoryFrustum);
    WorldControllerRenderTarget* pInventoryTarget = CharacterTarget();
    pInventoryTarget->InitPicking();

    MapTarget()->InitializeTarget(&kView, 256, true);
    NODE_PROPERTIES(MapTarget()->m_spRoot.m_pObject)->SetName("Map Scene Graph Root");
    NODE_PROPERTIES(MapTarget()->m_spCameraRoot.m_pObject)->SetName("Map Camera Root");
    DrawingCamera* pMapCamera = (DrawingCamera*)((EarlyCameraData&)MapTarget()->m_kCameraData).GetCamera().m_pObject;
    NODE_PROPERTIES(pMapCamera)->SetName("Map Camera");
    NiFrustum kMapFrustum;
    kMapFrustum.m_fLeft = -0.004096f;
    kMapFrustum.m_fRight = 0.004096f;
    kMapFrustum.m_fTop = 0.004096f;
    kMapFrustum.m_fBottom = -0.004096f;
    kMapFrustum.m_fNear = 1000.0f;
    kMapFrustum.m_fFar = 10000000.0f;
    pMapCamera->SetViewFrustum(kMapFrustum);

    g_pWorldController->m_kShadowCamera.Initialize(&kView);
    NODE_PROPERTIES(g_pWorldController->m_kShadowCamera.m_spRoot.m_pObject)->SetName("Shadow Scene Graph Root");
    NODE_PROPERTIES(g_pWorldController->m_kShadowCamera.m_spCameraRoot.m_pObject)->SetName("Shadow Camera Root");
    SetFarPlaneDistance(g_pWorldController->m_kShadowCamera.m_kCameraData, m_fRenderDistance);

    SetVolumeEffects(g_pWorldController->m_pAudioController, m_ucVolumeEffects);
    SetVolumeVoice(g_pWorldController->m_pAudioController, m_ucVolumeVoice);
    SetVolumeFootsteps(g_pWorldController->m_pAudioController, m_ucVolumeFootsteps);
    g_pWorldController->m_pAudioController->SetMusicVolume(m_fMusicVolume);
    g_pWorldController->m_pAudioController->SetUnknown18(m_ucUnknown58);

    g_pWorldController->m_pWeatherController = new StartupWeather(0);
    g_pWorldController->m_kWorldCamera.m_spRoot->AttachChild(g_pWorldController->m_pWeatherController->m_spSkyRoot, true);

    ReplaceEarlySceneObject(m_pWorldRoot, new EmptyNode);
    NODE_PROPERTIES(m_pWorldRoot)->SetName("worldRoot");
    SetLocalPosition(NODE_TRANSFORM(m_pWorldRoot), NiPoint3::ZERO);
    NODE_TRANSFORM(m_pWorldRoot)->SetLocalRotation(g_kIdentityMatrix);
    m_pWorldRoot->AttachChild(g_pWorldController->m_pWeatherController->m_spRainRoot, true);
    m_pWorldRoot->AttachChild(g_pWorldController->m_pWeatherController->m_spSnowRoot, true);
    m_pWorldRoot->AttachChild(g_pWorldController->m_pWeatherController->m_spStormRoot, true);
    g_pWorldController->m_kWorldCamera.m_spRoot->AttachChild(AsPointer(m_pWorldRoot), true);

    NiPointer<StartupDepth> spWorldDepth(new StartupDepth);
    spWorldDepth->SetName("worldObjectRoot zBufferProperty");
    spWorldDepth->SetTesting(true);
    spWorldDepth->SetWriting(true);

    EmptyNode* pProjectileRoot = new EmptyNode;
    NODE_PROPERTIES(pProjectileRoot)->SetName("WorldProjectileRoot");
    ResetSceneTransform(pProjectileRoot);
    AttachEarlyProperty(NODE_PROPERTIES(pProjectileRoot), spWorldDepth.m_pObject);
    m_pWorldRoot->AttachChild(pProjectileRoot, true);
    pProjectileRoot->UpdateProperties();
    g_pWorldController->m_pMobManager->m_pProjectileManager->m_pRootNode = pProjectileRoot;

    ReplaceEarlySceneObject(m_pWorldObjectRoot, new EmptyNode);
    NODE_PROPERTIES(m_pWorldObjectRoot)->SetName("WorldObjectRoot");
    SetLocalPosition(NODE_TRANSFORM(m_pWorldObjectRoot), NiPoint3::ZERO);
    NODE_TRANSFORM(m_pWorldObjectRoot)->SetLocalRotation(g_kIdentityMatrix);
    AttachEarlyProperty(NODE_PROPERTIES(m_pWorldObjectRoot), spWorldDepth.m_pObject);
    m_pWorldRoot->AttachChild(AsPointer(m_pWorldObjectRoot), true);

    ReplaceEarlySceneObject(m_pWorldPickObjectRoot, new EmptyNode);
    NODE_PROPERTIES(m_pWorldPickObjectRoot)->SetName("WorldPickObjectRoot");
    SetLocalPosition(NODE_TRANSFORM(m_pWorldPickObjectRoot), NiPoint3::ZERO);
    NODE_TRANSFORM(m_pWorldPickObjectRoot)->SetLocalRotation(g_kIdentityMatrix);
    AttachEarlyProperty(NODE_PROPERTIES(m_pWorldPickObjectRoot), spWorldDepth.m_pObject);
    m_pWorldRoot->AttachChild(AsPointer(m_pWorldPickObjectRoot), true);

    ReplaceEarlySceneObject(m_pWorldLandscapeRoot, new EmptyNode);
    NODE_PROPERTIES(m_pWorldLandscapeRoot)->SetName("WorldLandscapeRoot");
    SetLocalPosition(NODE_TRANSFORM(m_pWorldLandscapeRoot), NiPoint3::ZERO);
    NODE_TRANSFORM(m_pWorldLandscapeRoot)->SetLocalRotation(g_kIdentityMatrix);
    AttachEarlyProperty(NODE_PROPERTIES(m_pWorldLandscapeRoot), spWorldDepth.m_pObject);
    m_pWorldRoot->AttachChild(AsPointer(m_pWorldLandscapeRoot), true);

    EmptyNode* pSpellRoot = new EmptyNode;
    NODE_PROPERTIES(pSpellRoot)->SetName("WorldSpellRoot");
    ResetSceneTransform(pSpellRoot);
    AttachEarlyProperty(NODE_PROPERTIES(pSpellRoot), spWorldDepth.m_pObject);
    m_pWorldRoot->AttachChild(pSpellRoot, true);
    g_pWorldController->m_pMagicInstanceController->SetWorldSpellRoot(pSpellRoot);

    StartupFog* pFog = new StartupFog;
    pFog->SetFlag(false, 1);
    AttachEarlyProperty(NODE_PROPERTIES(pSpellRoot), pFog);

    EmptyNode* pVfxRoot = new EmptyNode;
    NODE_PROPERTIES(pVfxRoot)->SetName("WorldVFXRoot");
    ResetSceneTransform(pVfxRoot);
    AttachEarlyProperty(NODE_PROPERTIES(pVfxRoot), spWorldDepth.m_pObject);
    m_pWorldRoot->AttachChild(pVfxRoot, true);
    SetVfxRoot(g_pWorldController->m_pVFXManager, pVfxRoot);
    AttachEarlyProperty(NODE_PROPERTIES(pVfxRoot), pFog);
    StartupAmbientLight* pVfxLight = new StartupAmbientLight;
    SetVfxLight(g_pWorldController->m_pVFXManager, pVfxLight);
    ((AffectedLight*)pVfxLight)->AttachAffectedNode(((EarlyVfxManager*)g_pWorldController->m_pVFXManager)->GetRoot());

    EmptyNode* pArmRoot = new EmptyNode;
    NODE_PROPERTIES(pArmRoot)->SetName("WorldArmRoot");
    ResetSceneTransform(pArmRoot);
    AttachEarlyProperty(NODE_PROPERTIES(pArmRoot), spWorldDepth.m_pObject);
    g_pWorldController->m_kArmCamera.m_spRoot->AttachChild(pArmRoot, true);

    StartupWireframe* pWireframe = new StartupWireframe;
    ReplaceEarlySceneObject((StartupWireframe*&)m_pWireframeProperty, pWireframe);
    NODE_PROPERTIES(m_pWorldRoot)->AttachProperty((StartupWireframe*)m_pWireframeProperty);

    NiPointer<StartupVertexColor> spWorldVertexColor(new StartupVertexColor);
    spWorldVertexColor->SetName("worldRoot vertexColorProperty");
    spWorldVertexColor->SetSourceMode(VertexColorProperty::SOURCE_AMBIENT_DIFFUSE);
    spWorldVertexColor->SetLightingMode(VertexColorProperty::LIGHTING_ALL);
    NODE_PROPERTIES(m_pWorldRoot)->AttachProperty(spWorldVertexColor.m_pObject);
    NODE_PROPERTIES(g_pWorldController->m_kArmCamera.m_spRoot.m_pObject)->AttachProperty(spWorldVertexColor.m_pObject);
    NODE_PROPERTIES(CharacterTarget()->m_spRoot.m_pObject)->AttachProperty(spWorldVertexColor.m_pObject);
    NODE_PROPERTIES(MapTarget()->m_spRoot.m_pObject)->AttachProperty(spWorldVertexColor.m_pObject);

    EmptyNode* pGlareRoot = new EmptyNode;
    NODE_PROPERTIES(pGlareRoot)->SetName("glareRoot");
    ResetSceneTransform(pGlareRoot);
    pGlareRoot->AttachChild(AsPointer(g_pWorldController->m_pWeatherController->m_pSunGlare), true);
    g_pWorldController->m_kArmCamera.m_spRoot->AttachChild(pGlareRoot, true);

    TES3::Stream kCenterTargetStream;
    SetTexturePath(g_szTextures);
    sprintf(pcWorkBuffer, "%s\\menu_target.nif", "Meshes");
    if (!kCenterTargetStream.Load(pcWorkBuffer)) {
        ReportError("Failed to load screen center target \"%s\".\r\n\"%s\"", pcWorkBuffer, g_acStreamError);
    }
    NiPointer<TriShape> spCenterTarget = AsTriShape((StartupKindOfObject*)kCenterTargetStream.GetObjectAt(0));
    if (spCenterTarget) {
        AsPointer(g_pWorldController->m_pNodeCursor) = new EmptyNode;
        NODE_PROPERTIES(g_pWorldController->m_pNodeCursor)->SetName("Center Target");
        PlaceAtDistance(g_pWorldController->m_pNodeCursor, 1000.0f);
        g_pWorldController->m_pNodeCursor->AttachChild(spCenterTarget, true);
        g_pWorldController->m_kMenuCamera.m_spCameraRoot->AttachChild(AsPointer(g_pWorldController->m_pNodeCursor), true);
    } else {
        ReportError("Target \"%s\" is not an NiTriShape.\r\n", pcWorkBuffer);
    }
    g_pWorldController->CreateFilters();

    AsPointer(m_pActivationLight) = new StartupAmbientLight;
    NODE_PROPERTIES(m_pActivationLight)->SetName("activation ambientLight");
    SetAmbientColor(AsPointer(m_pActivationLight), 0.0f, 0.0f, 1.0f);
    m_pWorldObjectRoot->AttachChild(AsPointer(m_pActivationLight), true);
    g_pWorldController->m_kWorldCamera.MoveCameraRootToEnd();
    g_pWorldController->m_kArmCamera.MoveCameraRootToEnd();

    g_pWorldController->m_kMenuCamera.m_spCameraRoot->AttachChild(g_pWorldController->m_pMenuController->GetMainNode(), true);
    NODE_TRANSFORM(g_pWorldController->m_pMenuController->GetMainNode())->m_kLocalPosition = NiPoint3(0.0f, g_pWorldController->m_fProjectionDistance, 0.0f);
    g_pWorldController->m_kMenuCamera.m_spCameraRoot->AttachChild(g_pWorldController->m_pMenuController->GetHelpNode(), true);
    NODE_TRANSFORM(g_pWorldController->m_pMenuController->GetHelpNode())->m_kLocalPosition = NiPoint3(0.0f, g_pWorldController->m_fProjectionDistance, 0.0f);

    NiPointer<StartupMenuAlpha> spMenuAlpha(new StartupMenuAlpha);
    spMenuAlpha->m_usFlags |= 1;
    spMenuAlpha->m_usFlags |= 0x2000;
    NODE_PROPERTIES(g_pWorldController->m_kMenuCamera.m_spRoot.m_pObject)->AttachProperty(spMenuAlpha.m_pObject);

    NiPointer<StartupAmbientLight> spMenuAmbient(new StartupAmbientLight);
    spMenuAmbient->m_kAmbient.r = g_kPaletteWhite.x;
    spMenuAmbient->m_kAmbient.g = g_kPaletteWhite.y;
    spMenuAmbient->m_kAmbient.b = g_kPaletteWhite.z;
    spMenuAmbient->m_uiRevisionID++;
    ((AffectedLight*)spMenuAmbient.m_pObject)->AttachAffectedNode(g_pWorldController->m_kMenuCamera.m_spCameraRoot);
    g_pWorldController->m_kMenuCamera.m_spCameraRoot->AttachChild(spMenuAmbient, true);

    NiPointer<MaterialProperty> spFontMaterial(new MaterialProperty);
    spMenuAlpha->SetName("Camera Root Alpha Property");
    NODE_PROPERTIES(spMenuAmbient.m_pObject)->SetName("Camera Root Ambient Light");
    spFontMaterial->SetName("font materialProperty");
    SetAmbient(spFontMaterial, g_kPaletteWhite);
    SetDiffuse(spFontMaterial, g_kPaletteWhite);
    SetEmittance(spFontMaterial, g_kPaletteBlack);
    NODE_PROPERTIES(g_pWorldController->m_kMenuCamera.m_spCameraRoot.m_pObject)->AttachProperty(spFontMaterial.m_pObject);
    g_pWorldController->m_kMenuCamera.m_spRoot->UpdateEffects();
    g_pWorldController->m_kMenuCamera.m_spRoot->UpdateProperties();
    g_pWorldController->m_kMenuCamera.m_spRoot->Update(0.0f, false, true);

    GetPrivateProfileStringA("Movies", "Company Logo", "mwind_logo.bik", pcWorkBuffer, 512, ".\\Morrowind.ini");
    SetMovieAtSplash(m_pLoadScreenManager, false);
    m_pLoadScreenManager->Open(pcWorkBuffer, true, false, false, false, false, true);
    while (m_pLoadScreenManager->IsMoviePlaying()) {
        m_pLoadScreenManager->Render(true, true, true);
    }
    g_pGame->m_pLoadScreenManager->PickSplash(pcWorkBuffer, SPLASH_KIND_FLAG_ANY);
    g_pGame->m_pLoadScreenManager->ShowSplash(pcWorkBuffer, true, true);
    SetMovieAtSplash(g_pGame->m_pLoadScreenManager, true);
    if (!LoadAllPlugins()) return false;

    ((StartupMap*)g_pWorldController->m_pMapController)->FUN_0041dca0();
    ((StartupGame*)this)->FUN_00419670();
    ((StartupGame*)this)->FUN_00419c00();
    InitFloorPick();
    g_pWorldController->m_kWorldCamera.m_spRoot->UpdateProperties();
    ((StartupGame*)this)->FUN_0041a070();

    AsPointer(m_pGridString) = new EmptyNode;
    NODE_PROPERTIES(m_pGridString)->SetName("gridString");
    g_pWorldController->m_kMenuCamera.m_spCameraRoot->AttachChild(AsPointer(m_pGridString), true);
    m_pGridString->SetAppCulled(true);
    ((StartupDataHandler*)g_pDataHandler)->FUN_00487bb0(AsPointer(m_pGridString));

    AsPointer(m_pCollideString) = new EmptyNode;
    g_pWorldController->m_kMenuCamera.m_spCameraRoot->AttachChild(AsPointer(m_pCollideString), true);
    NODE_PROPERTIES(m_pCollideString)->SetName("collideString");
    m_pCollideString->SetAppCulled(true);
    ((StartupDataHandler*)g_pDataHandler)->FUN_00487bb0(AsPointer(m_pCollideString));

    AsPointer(m_pTextureString) = new EmptyNode;
    g_pWorldController->m_kMenuCamera.m_spCameraRoot->AttachChild(AsPointer(m_pTextureString), true);
    NODE_PROPERTIES(m_pTextureString)->SetName("textureString");
    g_pWorldController->m_kMenuCamera.m_spCameraRoot->AttachChild(g_pWorldController->m_pMouseController->GetCursorRoot(), false);

    StartupNode* pCameraRoot = (StartupNode*)((StartupCamera*)&g_pWorldController->m_kWorldCamera)->GetCameraRoot();
    ((StartupWeather*)g_pWorldController->m_pWeatherController)->SetSkyDomePosition(pCameraRoot->GetSkyPosition());
    CharacterTarget()->m_spRoot->UpdateProperties();
    CharacterTarget()->m_spRoot->UpdateEffects();
    CharacterTarget()->m_spRoot->Update(0.0f, false, true);
    MapTarget()->m_spRoot->UpdateProperties();
    MapTarget()->m_spRoot->UpdateEffects();
    MapTarget()->m_spRoot->Update(0.0f, false, true);
    g_pWorldController->m_kArmCamera.m_spRoot->UpdateProperties();
    g_pWorldController->m_kArmCamera.m_spRoot->UpdateEffects();
    g_pWorldController->m_kArmCamera.m_spRoot->Update(0.0f, false, true);
    g_pWorldController->m_kWorldCamera.m_spRoot->UpdateEffects();
    g_pWorldController->m_kWorldCamera.m_spRoot->UpdateProperties();
    m_pLoadScreenManager->LockMovie();
    g_pWorldController->m_kMenuCamera.m_spRoot->UpdateEffects();
    g_pWorldController->m_kMenuCamera.m_spRoot->UpdateProperties();
    g_pWorldController->m_kMenuCamera.m_spRoot->Update(0.0f, false, true);
    m_pLoadScreenManager->UnlockMovie();

    if (HasWaterRendererCapability() && g_pWorldController->m_bShadows) {
        g_pWorldController->m_pShadowManager->SetUseRealtimeShadows(true);
    } else {
        g_pWorldController->m_pShadowManager->SetUseRealtimeShadows(false);
    }
    g_pWorldController->m_kShadowCamera.MoveCameraRootToEnd();
    g_pWorldController->m_kShadowCamera.m_spRoot->UpdateEffects();
    g_pWorldController->m_kShadowCamera.m_spRoot->UpdateProperties();
    LogProgramFlow("Done Initalizing Main");
    if (g_pWorldController->m_pGvarCharGenState->m_fValue != 0.0f) m_pLoadScreenManager->ClearMovieState(true);
    m_bInitialized = true;
    MeshData* pMeshData = g_pDataHandler->GetNonDynamicData()->GetMeshData();
    pMeshData->LoadMesh("Meshes\\l\\light_torch10.nif");
    return true;
}
