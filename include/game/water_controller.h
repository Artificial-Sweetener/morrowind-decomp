// The water controller: water surface, ripples and splashes.
#ifndef GAME_WATER_CONTROLLER_H
#define GAME_WATER_CONTROLLER_H

#include <game/node_controllers.h>
#include <game/render_properties.h>
#include <game/tri_shape.h>
#include <ni/NiNode.h>

// What the shader water mirrors. Working names.
struct WaterReflection {
    char m_pad00[0x19];
    bool m_bCleared;                           // +0x19: filled with the fog colour, as indoors

    void FillWithFogColor();                   // 0x00656b00: working name
    void Render();                             // 0x006567c0: working name
};

class WaterController;
class WaterCouplerInit;
class WaterShaderRenderWindow;
class DataHandler;
class WorldController;
class NiRenderer;
struct Direct3DDevice;
struct NiRenderState;

struct WaterCouplerGrid {
    int m_iResolution[4];
    float m_fTileStepX;
    float m_fTileStepY;
    int m_iTileCountX;
    int m_iTileCountY;
    int m_iStartTileX;
    int m_iStartTileY;
};
MW_ASSERT_SIZE(WaterCouplerGrid, 0x28);

struct WaterShaderSettings {
    char m_pad00[0x18];
    int m_iTileCount;
    int m_iResolution;
};
MW_ASSERT_SIZE(WaterShaderSettings, 0x20);

struct WaterShaderTimers {
    unsigned int m_uiLastSurfaceUpdate;
    unsigned int m_uiLastReflectionUpdate;
    unsigned int m_uiLastRainRipple;
    unsigned int m_uiRainRemainder;
    unsigned int m_uiUnknown10;
};
MW_ASSERT_SIZE(WaterShaderTimers, 0x14);

// The water drawn with a pixel shader. Working names.
class WaterShader {
public:
    WaterShader();    // 0x0065bc30
    ~WaterShader();   // 0x0065bdf0
    long Initialize(WaterController* pWater, unsigned int uiTiles, unsigned int uiTextureDivisor, float fSize);   // 0x0065bf80
    void Release();                          // 0x0065be80
    void ReadSettings(WaterShaderSettings* pSettings);   // 0x0065c7c0
    void PrepareTextures();                  // 0x0065c4c0
    void SetSimulationParameter(int iParameter, float fValue);   // 0x0065e490
    void AddRipple(float fX, float fY);        // 0x0065c8d0: relative to the water's node
    void Update();                             // 0x0065d3e0
    void SetTiling(float fSize, float fTileSize);   // 0x0065c470
    void UpdateReflection();                   // 0x0065d5f0: working name
    long Render(int iArg1, int iArg2, int iArg3);   // 0x0065d640: working name
    void DrawSurface();                        // 0x0065dc00: working name
    // Called by the render window; both are empty in the release build.
    void PrepareDraw();                        // 0x007147e0: working name
    int DrawGeometry(void* pGeometry, int iArg);   // 0x004f1110: working name

    WaterCouplerInit* m_pCoupler;               // +0x00
    WaterReflection* m_pReflection;            // +0x04
    WaterCouplerGrid m_kGrid;                   // +0x08
    WaterShaderSettings m_kSettings;            // +0x30
    char m_pad50[0x64 - 0x50];
    Direct3DDevice* m_pDevice;                  // +0x64
    NiPointer<NiRenderer> m_spRenderer;         // +0x68
    char m_pad6C[0x80 - 0x6C];
    bool m_bEnabled;                            // +0x80
    char m_pad81[3];
    float m_fReflectionUpdateInterval;         // +0x84: seconds
    bool m_bUnknown88;                          // +0x88
    char m_pad89[0x90 - 0x89];
    float m_fTileOriginX;                      // +0x90: the corner of the surface
    float m_fTileOriginY;                      // +0x94
    bool m_bRaining;                           // +0x98
    float m_fRainRippleSize;                   // +0x9C
    float m_fRainRipplesPerSecond;             // +0xA0
    int m_iMaxRainRipplesPerFrame;             // +0xA4
    char m_padA8[0xDC - 0xA8];
    float m_fUnknownDC;                        // +0xDC
    float m_fUnknownE0;                        // +0xE0
    char m_padE4[0xF0 - 0xE4];
    NiPointer<NiProperty> m_spSurfaceProperty;  // +0xF0
    WaterShaderRenderWindow* m_pRenderWindow;  // +0xF4: owned by the surface property
    char m_padF8[4];
    unsigned int m_uiUnknownColorFC;           // +0xFC
    unsigned int m_uiUnknownColor100;          // +0x100
    unsigned int m_uiUnknownColor104;          // +0x104
    bool m_bRendererCapability;               // +0x108
    char m_pad109[3];
    DataHandler* m_pDataHandler;               // +0x10C
    WorldController* m_pWorldController;       // +0x110
    char m_pad114[0x214 - 0x114];
    WaterShaderTimers m_kTimers;               // +0x214
    bool m_bUnknown228;                         // +0x228
    char m_pad229[0x270 - 0x229];
    NiRenderState* m_pRenderState;             // +0x270
    bool m_bReflectionOutdated;                // +0x274
};
MW_ASSERT_OFFSET(WaterShader, m_kSettings, 0x30);
MW_ASSERT_OFFSET(WaterShader, m_kTimers, 0x214);
MW_ASSERT_OFFSET(WaterShader, m_pRenderState, 0x270);
MW_ASSERT_SIZE(WaterShader, 0x278);

class WaterController {
public:
    // The names below follow MWSE and the settings under [Water] in Morrowind.ini.
    struct Ripple {
        ~Ripple() {}                           // 0x0051c4e0
        NiPointer<NiAVObject> m_spShape;       // +0x00
        NiPointer<NodeController> m_spAlphaController;   // +0x04
        bool m_bActive;                        // +0x08
    };

    WaterController();    // 0x0051b700
    ~WaterController();   // 0x0051b880
    // Reads the settings and makes the surface and the ripples. Working name.
    void Initialize(float fSize);   // 0x0051bb30
    void CreateRipple(float fX, float fY, float fScale, float fSpeed, bool bActive);   // 0x0051c1e0
    void Update();        // 0x0051c880
    void Draw(NiCamera* pCamera, bool bOffscreen);   // 0x0051c550: with the shader; working name
    // How hard it rains, 0 to 1, for the ripples the shader draws.
    void SetRainAmount(float fAmount);   // 0x0051dab0: working name
    // Called after lightning and when the player wakes up, among others. Working name.
    void MarkDirty();   // 0x0051e150
    // Moves the water to the central grid cell. Working name; the linker folded it with 0x0048a540.
    void SetCentralGrid(int iX, int iY);   // 0x0051ba20
    float GetUnderwaterFrequency() { return m_fUnderwaterFrequency; }

    // Working names.
    void AttachTo(NiNode* pParent);           // 0x0051bb10: the water's node
    void CreateRippleNode(NiNode* pParent);   // 0x0051d2f0
    void CreateRipples(NiNode* pParent);      // 0x0051c9a0
    void CreateWaterNode();                   // 0x0051d790

    void HideRipples();                       // 0x0051c440

    void DeleteRipples() {
        if (m_pRipples) {
            delete[] m_pRipples;
            m_pRipples = 0;
        }
    }
    void CreateSurfaceTiles();                // inlined: working name
    void DeleteSurfaceTiles();                // 0x0051e170: working name
    // Whether the graphics card has what the shader needs. The argument is not
    // used. Working name.
    bool SupportsPixelShader(NiPointer<NiRenderer> spRenderer);   // 0x0051db90
    // These add the tiles of the surface to a node, for a square of the given
    // size. The second is for the shader, and named by the trace it writes.
    void CreateWaterGeometry(NiNode* pParent, float fSize);     // 0x0051e240
    void CreateWaterGeometryNV(NiNode* pParent, float fSize);   // 0x0051deb0
    // A flat square, with its texture repeated uiRepeats times along a side.
    // Null if there is not enough memory. Working name.
    TriShapeData* CreateSquare(float fSize, unsigned int uiTextureWidth, unsigned int uiRepeats, bool bNormals, bool bColors);   // 0x0051d470
    // Working name: how large a ripple grows, and how fast it plays.
    void SetRippleSpeed(Ripple* pRipple, float fScale, float fSpeed);   // 0x0051e860

    // What MarkDirty does.
    void MarkReflectionOutdated() {
        if (m_pShader && m_pShader->m_pReflection) {
            m_pShader->m_bReflectionOutdated = true;
            m_pShader->m_pReflection->m_bCleared = false;
        }
    }

    WaterShader* m_pShader;                    // +0x00
    bool m_bUsePixelShader;                    // +0x04: there are no ripple and splash nodes when set
    bool m_bWaterShown;                        // +0x05
    char* m_pcRippleTexturePath;               // +0x08
    NiPointer<FlipController> m_spFlipController;  // +0x0C
    NiPointer<TexturingProperty> m_spTexturing;    // +0x10
    NiPointer<AlphaProperty> m_spWaterAlpha;   // +0x14
    unsigned int m_uiSurfaceFrameCount;        // +0x18
    unsigned int m_uiRippleFrameCount;         // +0x1C
    float m_fSurfaceBeginTime;                 // +0x20: FLT_MAX until the first update; working name
    float m_fSurfaceEndTime;                   // +0x24: working name
    float m_fTime;                             // +0x28
    unsigned int m_uiSurfaceFPS;               // +0x2C
    float m_fRippleSize;                       // +0x30: of the mesh, before scaling; working name
    float m_fRippleLifetime;                   // +0x34
    float m_afRippleScale[2];                  // +0x38: at the start and the end
    float m_afRippleAlphas[3];                 // +0x40
    float m_fRippleRotSpeed;                   // +0x4C
    unsigned int m_uiMaxNumberRipples;         // +0x50
    Ripple* m_pRipples;                        // +0x54: an array
    int m_iNearWaterRadius;                    // +0x58
    int m_iNearWaterPoints;                    // +0x5C
    float m_fUnderwaterFrequency;              // +0x60: what sounds are slowed to under water
    float m_fUnderwaterVolume;                 // +0x64
    float m_fNearWaterIndoorTolerance;         // +0x68
    float m_fNearWaterOutdoorTolerance;        // +0x6C
    char m_acNearWaterIndoorID[32];            // +0x70
    char m_acNearWaterOutdoorID[32];           // +0x90
    NiPointer<NiNode> m_spRippleNode;          // +0xB0
    NiPointer<NiNode> m_spWaterNode;           // +0xB4: at the height of the water
    NiPointer<NiAVObject>* m_pSurfaceTiles;    // +0xB8: m_uiSurfaceTileCount squared
    char* m_pcSurfaceTexturePath;              // +0xBC
    unsigned int m_uiSurfaceTileCount;         // +0xC0: along one side
    unsigned int m_uiTileTextureDivisor;       // +0xC4
};
MW_ASSERT_SIZE(WaterController, 0xC8);

// Writes to the shader water's log. Working name.
void __cdecl LogMessage(const char* pcFormat, ...);   // 0x00657d80

float GetCurrentWaterLevel();                      // 0x0051d760: working name; the water level

#endif // GAME_WATER_CONTROLLER_H
