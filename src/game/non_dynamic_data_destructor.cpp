// TES3::NonDynamicData: throwing away the loaded game data.
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/game_setting.h>
#include <game/iterated_list.h>
#include <game/mesh_data.h>
#include <game/stl_list.h>
#include <game/tes3_file.h>
#include <ni/NiNode.h>
#include <ni/NiRefObject.h>
#include <ni/NiWireframeProperty.h>

// Only its reference count matters here; it has no header of its own yet.
class NiSourceTexture : public NiRefObject {};

NonDynamicData::~NonDynamicData() {
    for (StlList::Node* p = m_pGameFiles->GetHead(); p; p = m_pGameFiles->GetNextNode(p)) {
        delete (TES3File*)p->m_pData;
        p->m_pData = 0;
    }
    m_spCollisionWireframeProperty = 0;
    delete m_pGameFiles;
    delete m_pObjects;
    delete m_pSpells;
    delete m_pMeshData;
    delete m_pCells;
    delete m_pAllObjectsById;
    delete m_pAllDialoguesById;
    delete (GameSettingTable*)m_ppGameSettings;
    delete m_pRaces;
    delete m_pRegions;
    delete m_pBirthsigns;
    delete m_pStartScripts;
    delete m_pClasses;
    delete m_pScripts;
    delete m_pFactions;
    delete m_pSounds;
    delete m_pSoundGenerators;
    delete m_pLights;
    delete m_pGlobals;
    delete m_pDialogues;
    delete m_pLandTextures;
    delete m_pInitiallyLoadedObjects;
    delete m_pLastLoadedOrSavedGame;
}
