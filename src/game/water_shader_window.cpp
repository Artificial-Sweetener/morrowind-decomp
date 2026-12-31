// The pixel shader water's render window. It is apart from the water's own
// methods: the original calls them from here.
#include <game/water_shader.h>

long WaterShaderRenderWindow::Prepare(int, int, int, int, int, int, int iArg7, int) {   // 0x006544f0
    if (m_pWater) {
        WaterShader* pShader = m_pWater->m_pShader;
        if (pShader && pShader->m_pDevice) {
            pShader->PrepareDraw();
        }
    }
    if (m_pInputState) {
        m_pInputState->Apply(iArg7);
    }
    return 0;
}

long WaterShaderRenderWindow::Render(int iArg1, int iArg2, int, int, int, int, int iArg7, int) {   // 0x00654540
    long lResult = 0;
    if (m_pWater) {
        WaterShader* pShader = m_pWater->m_pShader;
        if (pShader && pShader->m_pDevice) {
            lResult = pShader->Render(iArg1, iArg2, iArg7);
        } else {
            LogMessage("TES3NVWaterLake object is NULL!\n");
        }
    } else {
        LogMessage("Water is null!\n");
    }
    return lResult;
}

long WaterShaderRenderWindow::RenderGeometry(WaterGeometryView* pGeometry, int iArg2, int, int, int, int, int, int) {   // 0x006545a0
    if (m_pWater) {
        WaterShader* pShader = m_pWater->m_pShader;
        if (pShader && pShader->m_pDevice) {
            pShader->DrawGeometry(pGeometry, iArg2);
        } else {
            LogMessage("water lake is null in CTD object!\n");
        }
        if (pGeometry->m_pState) {
            pGeometry->m_pState->SetEnabled(0);
        }
    } else {
        LogMessage("Water is null!\n");
    }
    return 0;
}
