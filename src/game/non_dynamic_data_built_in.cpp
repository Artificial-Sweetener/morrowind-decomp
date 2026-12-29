// TES3::NonDynamicData: the objects that exist even when no file has them.
#include <stdio.h>
#include <string.h>
#include <game/cell.h>
#include <game/container.h>
#include <game/data_loader.h>
#include <game/debug.h>
#include <game/door.h>
#include <game/misc_item.h>
#include <game/object_type.h>
#include <game/static.h>
#include <game/string_buffer.h>
#include <game/weapon.h>

const int GOLD_PILE_COUNT = 5;
const int SOUL_GEM_COUNT = 6;

// Has a method of Misc that its header does not have yet.
struct BuiltInMisc : public Misc {
    void SetIcon(const char* pcPath);   // 0x004d3660 (folded)
};

// Puts an object in the list of all objects.
template <class T> static inline void ListObject(ReferenceList* pList, T* const& rpObject) {
    pList->PushBack((Reference*)rpObject);
}

// Lists a new object. rpObject is one of the globals that hold them.
template <class T> static inline void AddBuiltIn(DataLoader* pData, T*& rpObject) {
    pData->m_pObjects->PushBack((Reference*)rpObject);
    pData->m_pAllObjectsById->Add(rpObject->GetObjectID(), (BaseObject*)rpObject);
    rpObject->SetObjectModified(false);
}

template <class T> static inline bool HasModel(T*& rpObject) {
    return rpObject->GetModelPath() && strlen(rpObject->GetModelPath());
}

static inline void AddToMap(ObjectMapContainer* pMap, BaseObject* pObject) {
    pMap->Add(pObject->GetObjectID(), pObject);
}

static inline BaseObject* FindObject(NonDynamicData* pData, const char* pcID) {
    return pData->m_pAllObjectsById->Find(pcID);
}

static inline void AddMisc(DataLoader* pData, Misc* const& rpObject) {
    AddToMap(pData->m_pAllObjectsById, rpObject);
    ListObject(pData->m_pObjects, rpObject);
}

void DataLoader::CreateBuiltInObjects() {
    BaseObject* pFound;
    char* pcText = g_kThreadSafeStringBuffer.Get();
    g_pDoorMarker = 0;
    g_pNorthMarker = 0;
    g_pPrisonMarker = 0;
    g_pTempleMarker = 0;
    g_pDivineMarker = 0;
    g_pTravelMarker = 0;

    pFound = FindObject(this, "DoorMarker");
    g_pDoorMarker = (Static*)pFound;
    if (!pFound) {
        g_pDoorMarker = new Static;
        g_pDoorMarker->SetID("DoorMarker");
        g_pDoorMarker->SetModelPath("Marker_Arrow.nif");
        AddBuiltIn(this, g_pDoorMarker);
    }
    g_pDoorMarker->SetFlag400(false);

    pFound = FindObject(this, "TravelMarker");
    g_pTravelMarker = (Static*)pFound;
    if (!pFound) {
        g_pTravelMarker = new Static;
        g_pTravelMarker->SetID("TravelMarker");
        g_pTravelMarker->SetModelPath("Marker_Travel.nif");
        AddBuiltIn(this, g_pTravelMarker);
    }
    g_pTravelMarker->SetFlag400(false);

    pFound = FindObject(this, "NorthMarker");
    g_pNorthMarker = (Static*)pFound;
    if (!pFound) {
        g_pNorthMarker = new Static;
        g_pNorthMarker->SetID("NorthMarker");
        g_pNorthMarker->SetModelPath("Marker_North.nif");
        AddBuiltIn(this, g_pNorthMarker);
    }
    g_pNorthMarker->SetFlag400(false);

    // This one is a door, not a static.
    pFound = FindObject(this, "PrisonMarker");
    g_pPrisonMarker = (Static*)pFound;
    if (!pFound || pFound->m_kObjectType.Get() != OBJECT_TYPE_DOOR) {
        if (g_pPrisonMarker) delete g_pPrisonMarker;
        g_pPrisonMarker = (Static*)new Door;
        g_pPrisonMarker->SetID("PrisonMarker");
        g_pPrisonMarker->SetModelPath("Marker_Prison.nif");
        AddBuiltIn(this, g_pPrisonMarker);
    }
    g_pPrisonMarker->SetFlag400(true);

    pFound = FindObject(this, "TempleMarker");
    g_pTempleMarker = (Static*)pFound;
    if (!pFound) {
        g_pTempleMarker = new Static;
        g_pTempleMarker->SetID("TempleMarker");
        g_pTempleMarker->SetModelPath("Marker_Temple.nif");
        AddBuiltIn(this, g_pTempleMarker);
    }
    g_pTempleMarker->SetFlag400(true);

    pFound = FindObject(this, "DivineMarker");
    g_pDivineMarker = (Static*)pFound;
    if (!pFound) {
        g_pDivineMarker = new Static;
        g_pDivineMarker->SetID("DivineMarker");
        g_pDivineMarker->SetModelPath("Marker_Divine.nif");
        AddBuiltIn(this, g_pDivineMarker);
    }
    g_pDivineMarker->SetFlag400(true);

    int i;
    for (i = 0; i < GOLD_PILE_COUNT; i++) {
        g_akGoldData[i].m_pObject = (Misc*)FindObject(this, g_akGoldData[i].m_pcID);
        if (g_akGoldData[i].m_pObject) {
            if (g_akGoldData[i].m_pObject->m_kObjectType.Get() != OBJECT_TYPE_MISC_ITEM) {
                ReportWarning("%s is not defined as a Misc Object.\r\n", g_akGoldData[i].m_pcID);
            }
            if (g_akGoldData[i].m_pObject->m_lValue != g_akGoldData[i].m_iValue) {
                ReportWarning("%s does not have the proper value of %d.\r\n", g_akGoldData[i].m_pcID, g_akGoldData[i].m_iValue);
            }
        } else {
            g_akGoldData[i].m_pObject = new Misc;
            g_akGoldData[i].m_pObject->SetID(g_akGoldData[i].m_pcID);
            g_akGoldData[i].m_pObject->m_lValue = g_akGoldData[i].m_iValue;
            g_akGoldData[i].m_pObject->SetName("Gold");
            ((BuiltInMisc*)g_akGoldData[i].m_pObject)->SetIcon("M\\TX_GOLD_001.TGA");
            sprintf(pcText, "M\\%s.NIF", g_akGoldData[i].m_pcID);
            g_akGoldData[i].m_pObject->SetModelPath(pcText);
            AddMisc(this, g_akGoldData[i].m_pObject);
        }
    }

    for (i = 0; i < SOUL_GEM_COUNT; i++) {
        g_akSoulGemData[i].m_pObject = (Misc*)FindObject(this, g_akSoulGemData[i].m_pcID);
        if (g_akSoulGemData[i].m_pObject) {
            if (g_akSoulGemData[i].m_pObject->m_kObjectType.Get() != OBJECT_TYPE_MISC_ITEM) {
                ReportWarning("%s is not defined as a Misc Object.\r\n", g_akSoulGemData[i].m_pcID);
            }
        } else {
            g_akSoulGemData[i].m_pObject = new Misc;
            g_akSoulGemData[i].m_pObject->SetID(g_akSoulGemData[i].m_pcID);
            g_akSoulGemData[i].m_pObject->SetName(g_akSoulGemData[i].m_pcName);
            ((BuiltInMisc*)g_akSoulGemData[i].m_pObject)->SetIcon(g_akSoulGemData[i].m_pcIcon);
            g_akSoulGemData[i].m_pObject->SetModelPath(g_akSoulGemData[i].m_pcModel);
            g_akSoulGemData[i].m_pObject->m_lValue = g_akSoulGemData[i].m_iValue;
            g_akSoulGemData[i].m_pObject->m_fWeight = g_akSoulGemData[i].m_fWeight;
            AddMisc(this, g_akSoulGemData[i].m_pObject);
        }
    }

    pFound = FindObject(this, "VFX_DefaultCast");
    g_pVFXDefaultCast = (Static*)pFound;
    if (!pFound) {
        g_pVFXDefaultCast = new Static;
        g_pVFXDefaultCast->SetID("VFX_DefaultCast");
        if (!HasModel(g_pVFXDefaultCast)) g_pVFXDefaultCast->SetModelPath("VFX_DefaultCast.NIF");
        AddBuiltIn(this, g_pVFXDefaultCast);
    }

    // The bolt is ammunition.
    pFound = FindObject(this, "VFX_DefaultBolt");
    g_pVFXDefaultBolt = (Static*)pFound;
    if (!pFound) {
        g_pVFXDefaultBolt = (Static*)new Weapon;
        g_pVFXDefaultBolt->SetID("VFX_DefaultBolt");
        if (!HasModel(g_pVFXDefaultBolt)) g_pVFXDefaultBolt->SetModelPath("VFX_DefaultBolt.NIF");
        ((Weapon*)g_pVFXDefaultBolt)->m_cWeaponType = WEAPON_TYPE_BOW;
        g_pVFXDefaultBolt->m_kObjectType.Set(OBJECT_TYPE_AMMO);
        AddBuiltIn(this, g_pVFXDefaultBolt);
    }

    pFound = FindObject(this, "VFX_DefaultHit");
    g_pVFXDefaultHit = (Static*)pFound;
    if (!pFound) {
        g_pVFXDefaultHit = new Static;
        g_pVFXDefaultHit->SetID("VFX_DefaultHit");
        if (!HasModel(g_pVFXDefaultHit)) g_pVFXDefaultHit->SetModelPath("VFX_DefaultHit.NIF");
        AddBuiltIn(this, g_pVFXDefaultHit);
    }

    pFound = FindObject(this, "VFX_DefaultArea");
    g_pVFXDefaultArea = (Static*)pFound;
    if (!pFound) {
        g_pVFXDefaultArea = new Static;
        g_pVFXDefaultArea->SetID("VFX_DefaultArea");
        if (!HasModel(g_pVFXDefaultArea)) g_pVFXDefaultArea->SetModelPath("VFX_DefaultArea.NIF");
        AddBuiltIn(this, g_pVFXDefaultArea);
    }

    pFound = FindObject(this, "LootBag");
    g_pLootBag = (Container*)pFound;
    if (!pFound) {
        g_pLootBag = new Container;
        g_pLootBag->SetID("LootBag");
        if (!HasModel(g_pLootBag)) g_pLootBag->SetModelPath("o\\LootBag.NIF");
        AddBuiltIn(this, g_pLootBag);
    }
}
