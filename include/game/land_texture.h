// TES3::LandTexture (LTEX): a terrain texture. Members after BaseObject are
// working names.
#ifndef GAME_LAND_TEXTURE_H
#define GAME_LAND_TEXTURE_H

#include <ni/NiAVObject.h>
#include <ni/NiRefObject.h>
#include <game/iterated_list.h>
#include <game/object.h>

class LandTexture;

// A counted reference to a texture or a property. Unlike NiPointer it can be
// assigned from another reference.
class CountedReference {
public:
    CountedReference(NiRefObject* pObject = 0) {
        m_pObject = pObject;
        if (m_pObject) m_pObject->IncRefCount();
    }
    CountedReference(const CountedReference& kOther) {
        m_pObject = kOther.m_pObject;
        if (m_pObject) m_pObject->IncRefCount();
    }
    ~CountedReference() {
        // written as a comparison: it uses more of VC6's inlining budget, which
        // decides where the texture functions call this instead of expanding it
        if (m_pObject != 0) m_pObject->DecRefCount();
    }
    CountedReference& operator=(const CountedReference& kOther) {   // 0x00490bf0 out of line
        if (m_pObject != kOther.m_pObject) {
            if (m_pObject) m_pObject->DecRefCount();
            m_pObject = kOther.m_pObject;
            if (m_pObject) m_pObject->IncRefCount();
        }
        return *this;
    }
    CountedReference& operator=(NiRefObject* pObject) {
        if (m_pObject != pObject) {
            if (m_pObject) m_pObject->DecRefCount();
            m_pObject = pObject;
            if (m_pObject) m_pObject->IncRefCount();
        }
        return *this;
    }
    operator NiRefObject*() const { return m_pObject; }
    NiRefObject* operator->() const { return m_pObject; }

    NiRefObject* m_pObject;
};

// An entry of a land texture's user list: the property that shows the texture,
// alone or blended with another one.
struct LandTextureUser {
    LandTexture* m_pBlended;               // +0x00: the other one, or null
    CountedReference m_spProperty;         // +0x04: a TexturingProperty
};

class LandTexture : public BaseObject {
public:
    LandTexture();                                      // 0x004c9490
    virtual ~LandTexture();                             // 0x004c9590
    virtual bool LoadObjectSpecific(TES3File* pFile);   // 0x004c97c0
    virtual bool SaveRecordSpecific(TES3File* pFile);   // 0x004c9860
    void CopyFrom(LandTexture* pFrom, int iUnused);     // 0x004c96c0
    CountedReference GetTexture();                // 0x004c97a0
    // Finds the texture among the loaded files, or loads it. True only if it was
    // loaded now.
    bool LoadTexture();                                 // 0x004c9900
    bool UnloadTexture();                               // 0x004c9ba0
    // The property that shows this texture, blended with another one if that
    // is not null. All land that shows the same shares it.
    NiPointer<NiProperty> GetProperty(LandTexture* pBlended);   // 0x004c9d50

    char m_szID[32];                       // +0x10
    CountedReference m_spTexture;          // +0x30
    char m_szFilename[0x104];              // +0x34
    int m_iIndexInTexturesList;            // +0x138 (MWSE name)
    int m_iIndex;                          // +0x13C: the INTV value
    IteratedList* m_pUsers;                // +0x140
};
MW_ASSERT_OFFSET(LandTexture, m_spTexture, 0x30);
MW_ASSERT_OFFSET(LandTexture, m_pUsers, 0x140);
MW_ASSERT_SIZE(LandTexture, 0x144);

extern int g_iLandTextureSaveIndex;        // 0x007caf24: the next index written

#endif // GAME_LAND_TEXTURE_H
