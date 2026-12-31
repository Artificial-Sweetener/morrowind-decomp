// Constructors and destructors of classes whose base class lives elsewhere.
// Class and member names are working names.
#include <ni/NiRefObject.h>

// A base with a virtual destructor, at 0x006c5790 / 0x006c5820.
class StreamedBase {
public:
    StreamedBase();                             // 0x006c5790
    virtual ~StreamedBase();                    // 0x006c5820
    char m_pad04[0x10];
    int m_iValue;                               // +0x14
};

class StreamedInt : public StreamedBase {
public:
    StreamedInt(int iValue);                    // 0x004f1b10
    virtual ~StreamedInt();                     // 0x004f1b60
};

StreamedInt::StreamedInt(int iValue) {
    m_iValue = iValue;
}

StreamedInt::~StreamedInt() {
    m_iValue = 0;
}

class StreamedOther : public StreamedBase {
public:
    StreamedOther();
    virtual ~StreamedOther();                   // 0x00589660
};

StreamedOther::StreamedOther() {}

StreamedOther::~StreamedOther() {
    m_iValue = 0;
}

class ForwardedBase {
public:
    ForwardedBase(int iValue);                  // 0x00401000
    virtual void Slot00();
    char m_pad04[8];
    int m_iKind;                                // +0x0C
};

class ForwardedKind2 : public ForwardedBase {
public:
    ForwardedKind2(int iValue);                 // 0x00439830
};

ForwardedKind2::ForwardedKind2(int iValue) : ForwardedBase(iValue) {
    m_iKind = 2;
}

class ScaledBase {
public:
    ScaledBase();                               // 0x004242e0
    virtual void Slot00();
    char m_pad04[0x90];
    float m_fScale;                             // +0x94
    char m_pad98[8];
    int m_iCount;                               // +0xA0
};

class ScaledDerived : public ScaledBase {
public:
    ScaledDerived();                            // 0x00424c00
    virtual void Slot00();
};

ScaledDerived::ScaledDerived() {
    m_iCount = 0;
    m_fScale = 1.0f;
}

class RefBase {
public:
    RefBase();                                  // 0x006fc540
    virtual void Slot00();
    char m_pad04[0x30];
};

class RefHolder : public RefBase {
public:
    RefHolder(NiRefObject* pObject);            // 0x0051f100
    virtual void Slot00();
    int m_iField34;                             // +0x34
    NiPointer<NiRefObject> m_spObject;          // +0x38
};

RefHolder::RefHolder(NiRefObject* pObject) : m_spObject(pObject) {
    m_iField34 = 0;
}

#include <game/water_shader.h>

WaterCoupler::WaterCoupler() {
    m_pHeightSimulation = 0;
    m_pNormalSimulation = 0;
    m_pUnknown38 = 0;
    m_apTextures[0] = 0;
    m_apTextures[1] = 0;
    m_apTextures[2] = 0;
    m_apTextures[3] = 0;
    m_ulVertexShader = 0;
    m_ulTilingShader = 0;
    m_iUnknownE4 = 0;
    m_pDevice = 0;
}

WaterCoupler::~WaterCoupler() {
    LogMessage("WaterCoupler::~WaterCoupler()\n");
    ReleaseParts();
}

class SettingsBase {
public:
    SettingsBase();                             // 0x006e9ed0
    virtual void Slot00();
    char m_pad04[0x10];
};

class SettingsObject : public SettingsBase {
public:
    SettingsObject();                           // 0x004768e0
    virtual void Slot00();
    short m_sField14;                           // +0x14
    char m_pad16[2];
    bool m_bField18;                            // +0x18
    char m_pad19[3];
    int m_iField1C;                             // +0x1C
    int m_iField20;                             // +0x20
    int m_iField24;                             // +0x24
    int m_iField28;                             // +0x28
    int m_iField2C;                             // +0x2C
    int m_iField30;                             // +0x30
    int m_iField34;                             // +0x34
};

SettingsObject::SettingsObject()
    : m_sField14(0), m_bField18(false), m_iField20(0), m_iField28(0), m_iField2C(0), m_iField34(0) {
    m_iField1C = 4;
    m_iField24 = -1;
    m_iField30 = 3;
}

class TwoFlagged {
public:
    TwoFlagged(int iValue, bool bFlag);         // 0x004f6080
    virtual void Slot00();
    int m_iValue;                               // +0x04
    int m_iField08;                             // +0x08
    int m_iField0C;                             // +0x0C
    bool m_bFirst;                              // +0x10
    char m_pad11[3];
    int m_iField14;                             // +0x14
    int m_iField18;                             // +0x18
    int m_iField1C;                             // +0x1C
    bool m_bSecond;                             // +0x20
};

TwoFlagged::TwoFlagged(int iValue, bool bFlag) {
    m_bFirst = bFlag;
    m_iField14 = 0;
    m_iField18 = 0;
    m_iField1C = 0;
    m_iField08 = 0;
    m_iField0C = 0;
    m_iValue = iValue;
    m_bSecond = bFlag;
}
