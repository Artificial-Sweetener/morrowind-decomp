// TES3::BaseObject and Object: flags, the record header and loading the
// object's mesh.
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <game/ai_config.h>
#include <game/data_handler.h>
#include <game/object.h>
#include <game/static.h>
#include <game/tes3_file.h>
#include <game/util.h>
#include <ni/NiNode.h>

void BaseObject::SetSourceMod(TES3File* pFile) {
    m_pSourceMod = pFile;
}

void Object::SetOwningCollection(ReferenceList* pList) {
    m_pOwningCollection = pList;
}

void BaseObject::SetSharedStrings(bool bShared) {
    if (bShared) m_uiObjectFlags |= 8;
    else m_uiObjectFlags &= ~8;
}

void BaseObject::SetFlag100(bool bSet) {
    if (bSet) m_uiObjectFlags |= 0x100;
    else m_uiObjectFlags &= ~0x100;
}

void BaseObject::SetFlag200(bool bSet) {
    if (bSet) m_uiObjectFlags |= 0x200;
    else m_uiObjectFlags &= ~0x200;
}

void BaseObject::SetFlag40(bool bSet) {
    if (bSet) m_uiObjectFlags |= 0x40;
    else m_uiObjectFlags &= ~0x40;
}

void BaseObject::SetFlag80(bool bSet) {
    if (bSet) m_uiObjectFlags |= 0x80;
    else m_uiObjectFlags &= ~0x80;
}

void BaseObject::SetDisabled(bool bDisabled) {
    if (bDisabled) m_uiObjectFlags |= 0x800;
    else m_uiObjectFlags &= ~0x800;
}

TES3File* BaseObject::GetSourceMod() { return m_pSourceMod; }

// Only the modified and "blocked" flags (0x420) go into the file.
bool BaseObject::WriteFileHeader(TES3File* pFile) {
    pFile->WriteRecordHeader(m_kObjectType.m_iType, m_uiObjectFlags & 0x420);
    return true;
}

BaseObject::BaseObject() {
    m_uiObjectFlags = 0;
    m_pSourceMod = 0;
}

static inline void ClearSceneRoot(NiPointer<NiNode>& spScene) {
    if (spScene.m_pObject) {
        NiRefObject* pRef = spScene.m_pObject;
        pRef->m_uiRefCount--;
        if (pRef->m_uiRefCount == 0) delete pRef;
        spScene.m_pObject = 0;
    }
}

Object::Object() {
    m_pPreviousInCollection = 0;
    m_pNextInCollection = 0;
    m_kObjectType.m_iType = 0;
    ClearSceneRoot(m_spSceneNode);
    m_pOwningCollection = 0;
    m_pReferenceToThis = 0;
    m_spSceneCollisionRoot = 0;
}

static inline char** GetObjectIDSlot(PhysicalObject* pObject) {
    return &pObject->m_pcObjectID;
}

// The two slot accesses keep the collision-root assignment out of line here.
PhysicalObject::PhysicalObject() {
    m_pBoundingBox = 0;
    *GetObjectIDSlot(this) = 0;
    TES3_SetStringSlot(GetObjectIDSlot(this), 0);
}

bool BaseObject::IsEditorMarker() {
    if (!this) return false;
    switch (m_kObjectType.m_iType) {
    case 'ITCA':
        if (!_stricmp(GetModelPath(), "EditorMarker.NIF")) return true;
        return false;
    case 'HGIL':
        if (strlen(GetModelPath()) == 0) return true;
        return false;
    case 'ROOD':
        if ((BaseObject*)g_pPrisonMarker == this) return true;
        return false;
    case 'TATS':
        if ((BaseObject*)g_pDoorMarker == this || (BaseObject*)g_pTravelMarkerObject == this || (BaseObject*)g_pTempleMarker == this
            || (BaseObject*)g_pDivineMarker == this || (BaseObject*)g_pNorthMarker == this) {
            return true;
        }
        return false;
    }
    return false;
}
