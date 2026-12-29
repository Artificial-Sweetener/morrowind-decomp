// Startup, render-state and small recursive helpers. Class and member names
// are working names unless a header already has the class.
#include <game/global_variable.h>
#include <game/loaded_records.h>
#include <game/mobile.h>
#include <game/node_properties.h>
#include <game/world_controller.h>
#include <ni/NiRefObject.h>

extern "C" {
__declspec(dllimport) void* __cdecl calloc(unsigned int uiCount, unsigned int uiSize);
__declspec(dllimport) void __cdecl free(void* pBlock);
__declspec(dllimport) int __stdcall DeleteFileA(const char* pcName);
__declspec(dllimport) unsigned int __stdcall GetPrivateProfileIntA(const char* pcSection, const char* pcKey,
    int iDefault, const char* pcFile);
}
extern "C" void* __cdecl memset(void* pDest, int iValue, unsigned int uiSize);
#pragma intrinsic(memset)

typedef void (*WarningHandler)(const char* pcText, const char* pcTitle);
void SetWarningHandler(WarningHandler pfnHandler);          // 0x00694450
void ShowTitledWarning(const char* pcText, const char* pcTitle);   // 0x00476c40

extern bool g_bSkipProgramFlows;                // 0x007c8f73
extern char g_acProgramFlowText[260];           // 0x007c8b7c
extern char g_acProgrammerText[260];            // 0x007c8e58
extern char g_acWarningText[260];               // 0x007c8d14

void InitialiseLogs() {                         // 0x00476c70
    SetWarningHandler(ShowTitledWarning);
    DeleteFileA("Warnings.txt");
    DeleteFileA("ProgramFlow.txt");
    DeleteFileA("ProgrammerOutput.txt");
    g_bSkipProgramFlows = GetPrivateProfileIntA("General", "SkipProgramFlows", 0, ".\\Morrowind.ini") != 0;
    memset(g_acProgramFlowText, 0, sizeof(g_acProgramFlowText));
    memset(g_acProgrammerText, 0, sizeof(g_acProgrammerText));
    memset(g_acWarningText, 0, sizeof(g_acWarningText));
}

struct D3DDevice;
struct D3DDeviceVtbl {
    void* m_apSlots00[63];
    long (__stdcall* SetTextureStageState)(D3DDevice*, int, int, unsigned long);   // 0xFC
};
struct D3DDevice { D3DDeviceVtbl* m_pVtbl; };

class FilterSetter {
public:
    void SetFilters();                          // 0x00653ca0
    char m_pad00[0x214];
    D3DDevice* m_pDevice;                       // +0x214
};

void FilterSetter::SetFilters() {
    for (int i = 0; i < 4; i++) {
        m_pDevice->m_pVtbl->SetTextureStageState(m_pDevice, i, 0x10, 2);
        m_pDevice->m_pVtbl->SetTextureStageState(m_pDevice, i, 0x11, 2);
        m_pDevice->m_pVtbl->SetTextureStageState(m_pDevice, i, 0x12, 0);
    }
}

// Not in node_properties.h: one more name there changes BodyPart::CreateNode.
struct CountedPropertyList : public PropertyList {
    int GetCount();                             // 0x004534a0
};

int CountedPropertyList::GetCount() {
    int iCount = m_spProperty != 0;
    if (m_pNext) iCount += ((CountedPropertyList*)m_pNext)->GetCount();
    return iCount;
}

class SampleObject;
class SampleSlots {
public:
    void Set(class SampleObject* pObject);      // 0x0042dc80
    char m_pad00[8];
    NiPointer<NiRefObject> m_aspSlots[12];      // +0x08
};

class SampleObject : public NiRefObject {
public:
    virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04(); virtual void V05();
    virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09(); virtual void V10();
    virtual int GetSlot();                      // 0x2C
};

void SampleSlots::Set(SampleObject* pObject) {
    if (pObject && pObject->GetSlot() < 12) {
        m_aspSlots[pObject->GetSlot()] = pObject;
    }
}

class SampleBuffer {
public:
    void Resize(unsigned short usCount);        // 0x00657d10
    char m_pad00[0x10];
    void* m_pData;                              // +0x10
    unsigned short m_usCount;                   // +0x14
};
void __cdecl ReportAllocationFailure(const char* pcName);   // 0x00657d80
extern const char g_acSampleBufferName[];       // 0x007be798

void SampleBuffer::Resize(unsigned short usCount) {
    m_usCount = 0;
    if (m_pData) {
        free(m_pData);
        m_pData = 0;
    }
    if (usCount > 0) {
        m_pData = calloc(usCount, 2);
        if (!m_pData) ReportAllocationFailure(g_acSampleBufferName);
    } else {
        m_pData = 0;
    }
    m_usCount = usCount;
}

const int PENDING_QUICK_KEYS = 4;
// Quick keys pressed while the player could not use them: 0 or ACTION_QUICK_*.
extern int g_aiPendingQuickKeys[PENDING_QUICK_KEYS];   // 0x007d5598
void UI_UseQuickKey(int iAction);               // 0x006085c0

void UI_UsePendingQuickKeys() {                 // 0x00608b30
    if (!g_pWorldController->GetMobilePlayer()->IsAttackingOrCasting()
        && g_pWorldController->GetMobilePlayer()->m_aiEffectAttributes[EFFECT_ATTRIBUTE_PARALYZE] <= 0
        && g_pWorldController->GetMobilePlayer()->IsNotKnockedDownOrOut()) {
        for (int i = 0; i < PENDING_QUICK_KEYS; i++) {
            if (g_aiPendingQuickKeys[i]) {
                UI_UseQuickKey(g_aiPendingQuickKeys[i]);
                g_aiPendingQuickKeys[i] = 0;
            }
        }
    }
}

void ResetWorld::ResetGlobals() {               // 0x0040e8a0
    m_pGvarGameHour->SetFloatValue(12.0f);
    m_pGvarYear->SetFloatValue(427.0f);
    m_pGvarMonth->SetFloatValue(7.0f);
    m_pGvarDay->SetFloatValue(17.0f);
    m_pGvarDaysPassed->SetFloatValue(1.0f);
    m_pGvarTimescale->SetFloatValue(30.0f);
    m_pGvarCharGenState->SetFloatValue(0.0f);
    m_pGvarMonthsToRespawn->SetFloatValue(1.0f);
    g_pWorldController->m_bFlagLevitationDisabled = false;
    g_pWorldController->m_bFlagTeleportingDisabled = false;
}
