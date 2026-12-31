// Methods of the pixel shader water and its parts.
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/water_shader.h>

// From d3d8types.h.
enum {
    D3D_TRIANGLE_LIST = 4,     // D3DPT_TRIANGLELIST
    D3D_TRIANGLE_STRIP = 5,    // D3DPT_TRIANGLESTRIP
    D3D_INDEX16 = 101,         // D3DFMT_INDEX16
    WATER_VERTEX_SIZE = 36
};

int WaterMeshRef::GetCount() {   // 0x006567a0
    int iCount = 0;
    if (m_pData) {
        if (!m_pData->m_pCounter) {
            return iCount;
        }
        iCount = m_pData->m_pCounter->GetCount();
    }
    return iCount;
}

void WaterSimulation::SetParameter(float fValue) {   // 0x00652180
    m_fParameter = fValue;
    Apply();
}

void WaterSimulation::SetSimulationMode(int iMode) {   // 0x00653bd0
    m_iSimulationMode = iMode;
    m_fUnknown14 = 0.9f;
    m_fUnknown25C = 0.9875f;
    m_fUnknown260 = 0.19f;
    m_fParameter = 0.16f;
    m_fUnknown258 = 0.3f;
    m_fUnknown24C = 0.6f;
    m_fUnknown250 = 0.42f;
    switch (iMode) {
    default:
        LogMessage("unrecognized sim mode!\n");
        break;
    case 1:
        Apply();
        m_iUnknown238 = 2;
        m_bUnknownA5 = false;
        m_bUnknownA7 = true;
        m_bUnknownA2 = false;
        LogMessage("Set sim mode to SM_NORMAL_NO_OUTPUT\n");
        break;
    case 0:
        Apply();
        m_iUnknown238 = 2;
        m_bUnknownA5 = true;
        m_bUnknownA7 = true;
        LogMessage("Set sim mode to NORMAL_GRAY\n");
        break;
    }
}

void WaterGridMesh::Draw(Direct3DDevice* pDevice) {   // 0x0065a090
    LogMessage("SimpleObject8::  Non-VertexBuffer rendering!  This will be slow!\n");
    switch (m_ePrimitiveType) {
    case D3D_TRIANGLE_LIST:
        pDevice->DrawIndexedPrimitiveUP(D3D_TRIANGLE_LIST, 0, m_usVertexCount, m_usIndexCount / 3, m_pIndices, D3D_INDEX16,
                                        m_pVertices, WATER_VERTEX_SIZE);
        // No break: a triangle list is drawn a second time as whatever the type says.
    case D3D_TRIANGLE_STRIP:
        pDevice->DrawIndexedPrimitiveUP(m_ePrimitiveType, 0, m_usVertexCount, m_usIndexCount - 2, m_pIndices, D3D_INDEX16,
                                        m_pVertices, WATER_VERTEX_SIZE);
        break;
    }
}

void WaterShader::SetTiling(float fSize, float fTileSize) {   // 0x0065c470
    WaterCouplerInit* pCoupler = m_pCoupler;
    if (pCoupler) {
        LogMessage("\n\n*********************************************************\n");
        LogMessage("Creating water geoemtry!\n\n");
        m_kGrid.m_fTileStepX = fSize / m_kGrid.m_iTileCountX;
        m_kGrid.m_fTileStepY = fSize / m_kGrid.m_iTileCountY;
        pCoupler->m_fTileStepX = m_kGrid.m_fTileStepX;
        pCoupler->m_fTileStepY = m_kGrid.m_fTileStepY;
        pCoupler->Rebuild();
    }
}

void WaterShader::UpdateReflection() {   // 0x0065d5f0
    if (m_pReflection && m_bReflectionOutdated == true) {
        if (g_pDataHandler->m_pCurrentInteriorCell && !g_pDataHandler->m_pCurrentInteriorCell->BehavesAsExterior()) {
            m_pReflection->FillWithFogColor();
        } else {
            m_pReflection->Render();
        }
        m_bReflectionOutdated = false;
    }
}

long WaterShader::Render(int, int, int) {   // 0x0065d640
    if (!m_bEnabled) {
        return 0x40000000;
    }
    if (m_pCoupler) {
        if (m_bUnknown88 == true) {
            for (int i = 0; i < 50; i++) {
                m_pCoupler->Step();
            }
            m_bUnknown88 = false;
        }
        if (m_bUnknown228 == true) {
            m_pCoupler->Step();
            m_bUnknown228 = false;
        }
        DrawSurface();
    }
    return 0x7cc00000;
}

// NOT MATCHING YET (0x0065f820): same size, registers swapped. The original
// loads the first simulation into ebx and then zeroes edi; ours does the
// reverse, and stores m_iUnknownE4 after `pop edi`. Local pointers, explicit
// destructor calls, a freeing helper and result variables do not move it.
long WaterCoupler::ReleaseParts() {
    if (m_pHeightSimulation) {
        delete m_pHeightSimulation;
        m_pHeightSimulation = 0;
    }
    if (m_pNormalSimulation) {
        delete m_pNormalSimulation;
        m_pNormalSimulation = 0;
    }
    if (m_pUnknown38) {
        delete m_pUnknown38;
        m_pUnknown38 = 0;
    }
    ReleaseTextures();
    if (m_pDevice) {
        m_pDevice->DeleteVertexShader(m_ulVertexShader);
        m_pDevice->DeleteVertexShader(m_ulTilingShader);
    }
    m_ulVertexShader = 0;
    m_ulTilingShader = 0;
    if (m_pDevice) {
        m_pDevice->Release();
        m_pDevice = 0;
    }
    m_iUnknownE4 = 0;
    return 0;
}

void WaterCoupler::ReleaseTextures() {   // 0x006602c0
    if (m_apTextures[0]) {
        delete m_apTextures[0];
        m_apTextures[0] = 0;
    }
    if (m_apTextures[1]) {
        delete m_apTextures[1];
        m_apTextures[1] = 0;
    }
    if (m_apTextures[2]) {
        delete m_apTextures[2];
        m_apTextures[2] = 0;
    }
    if (m_apTextures[3]) {
        delete m_apTextures[3];
        m_apTextures[3] = 0;
    }
}

NiPointer<NiRefObject> WaterSimulationPass::GetTexture(int iIndex) {   // 0x00660900
    return ((WaterSimulationTextures*)m_pSource)->Get(iIndex);
}

long WaterSimulationPass::Update() {   // 0x00660930
    Prepare();
    m_pSource->Refresh();
    SetSource(m_pSource->GetCurrent());
    m_pTarget->SetPair(m_iFirst, m_iSecond);
    m_pTarget->Refresh();
    return 0;
}
