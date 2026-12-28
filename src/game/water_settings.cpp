// WaterController: the settings under [Water] in Morrowind.ini, and what is made
// from them.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include <game/debug.h>
#include <game/game.h>
#include <game/string_buffer.h>
#include <game/util.h>
#include <game/water_controller.h>
#include <game/world_controller.h>

// Puts a setting's text in pcValue, and gives how long it is.
#define GET_SETTING(pcKey, pcDefault) GetPrivateProfileStringA("Water", pcKey, pcDefault, pcValue, 512, ".\\Morrowind.ini")

void WaterController::Initialize(float fSize) {   // 0x0051bb30
    bool bMissing = false;
    char* pcValue = g_kThreadSafeStringBuffer.Get();
    char* pcPath = g_kThreadSafeStringBuffer.GetSecondary();
    m_uiSurfaceFPS = GetPrivateProfileIntA("Water", "SurfaceFPS", 15, ".\\Morrowind.ini");
    m_uiSurfaceTileCount = GetPrivateProfileIntA("Water", "SurfaceTileCount", 8, ".\\Morrowind.ini");
    if (m_uiSurfaceTileCount <= 0) m_uiSurfaceTileCount = 1;
    m_uiTileTextureDivisor = GetPrivateProfileIntA("Water", "TileTextureDivisor", 2, ".\\Morrowind.ini");
    if (m_uiTileTextureDivisor <= 0) m_uiTileTextureDivisor = 1;
    if (GET_SETTING("SurfaceTexture", g_szEmptyString)) {
        sprintf(pcPath, "%s\\water\\%s", "Textures", pcValue);
    } else {
        bMissing = true;
        sprintf(pcPath, "%s\\water\\CAUST", "Textures");
    }
    m_pcSurfaceTexturePath = new char[strlen(pcPath) + 1];
    strcpy(m_pcSurfaceTexturePath, pcPath);
    if (GET_SETTING("SurfaceFrameCount", g_szEmptyString)) sscanf(pcValue, "%d", &m_uiSurfaceFrameCount);
    else bMissing = true;
    if (GET_SETTING("RippleTexture", g_szEmptyString)) {
        sprintf(pcPath, "%s\\water\\%s", "Textures", pcValue);
    } else {
        bMissing = true;
        sprintf(pcPath, "%s\\water\\ripple", "Textures");
    }
    m_pcRippleTexturePath = new char[strlen(pcPath) + 1];
    strcpy(m_pcRippleTexturePath, pcPath);
    if (GET_SETTING("RippleFrameCount", g_szEmptyString)) sscanf(pcValue, "%d", &m_uiRippleFrameCount);
    else bMissing = true;
    if (GET_SETTING("RippleLifetime", g_szEmptyString)) sscanf(pcValue, "%f", &m_fRippleLifetime);
    else bMissing = true;
    if (GET_SETTING("MaxNumberRipples", g_szEmptyString)) sscanf(pcValue, "%d", &m_uiMaxNumberRipples);
    else bMissing = true;
    if (GET_SETTING("RippleScale", g_szEmptyString)) sscanf(pcValue, "%f, %f", &m_afRippleScale[0], &m_afRippleScale[1]);
    else bMissing = true;
    if (GET_SETTING("RippleRotSpeed", g_szEmptyString)) sscanf(pcValue, "%f", &m_fRippleRotSpeed);
    else bMissing = true;
    if (GET_SETTING("RippleAlphas", g_szEmptyString)) {
        sscanf(pcValue, "%f, %f, %f", &m_afRippleAlphas[0], &m_afRippleAlphas[1], &m_afRippleAlphas[2]);
    } else {
        bMissing = true;
    }
    if (GET_SETTING("NearWaterRadius", "750")) m_iNearWaterRadius = atoi(pcValue);
    else bMissing = true;
    if (GET_SETTING("NearWaterPoints", "8")) m_iNearWaterPoints = atoi(pcValue);
    else bMissing = true;
    if (GET_SETTING("NearWaterUnderwaterFreq", "0.5")) sscanf(pcValue, "%f", &m_fUnderwaterFrequency);
    else bMissing = true;
    if (GET_SETTING("NearWaterUnderwaterVolume", "0.75")) sscanf(pcValue, "%f", &m_fUnderwaterVolume);
    else bMissing = true;
    if (GET_SETTING("NearWaterIndoorTolerance", "256")) sscanf(pcValue, "%f", &m_fNearWaterIndoorTolerance);
    else bMissing = true;
    if (GET_SETTING("NearWaterOutdoorTolerance", "512")) sscanf(pcValue, "%f", &m_fNearWaterOutdoorTolerance);
    else bMissing = true;
    if (GET_SETTING("NearWaterIndoorID", "NearWaterIndoorLoop")) strcpy(m_acNearWaterIndoorID, pcValue);
    else bMissing = true;
    // The game misspells the sound's name here.
    if (GET_SETTING("NearWaterOutdoorID", "NearWaterOutoorLoop")) strcpy(m_acNearWaterOutdoorID, pcValue);
    else bMissing = true;
    if (bMissing) ReportWarning("Add the \"[Water]\" stuff to your Morrowind.ini file.\r\n");

    if (g_pGame->m_bPixelshader && SupportsPixelShader(g_pWorldController->m_pRenderer)) {
        m_bUsePixelShader = true;
    } else {
        m_bUsePixelShader = false;
        g_pGame->SetPixelShader(false);
    }
    if (m_pShader) {
        delete m_pShader;
        m_pShader = 0;
    }
    if (m_bUsePixelShader) {
        LogMessage("Creating Lake water\n\n\n");
        m_pShader = new WaterShader;
        CreateWaterNode();
        CreateWaterGeometry(m_spWaterNode, fSize);
        m_pShader->Initialize(this, m_uiSurfaceTileCount, m_uiTileTextureDivisor, fSize);
    } else {
        CreateWaterNode();
        CreateWaterGeometry(m_spWaterNode, fSize);
    }
    if (!m_bUsePixelShader) {
        CreateRippleNode(m_spWaterNode);
        CreateRipples(m_spRippleNode);
    }
    m_spWaterNode->UpdateProperties();
    m_spWaterNode->UpdateEffects();
    m_spWaterNode->Update(0.0f, false, true);
}
