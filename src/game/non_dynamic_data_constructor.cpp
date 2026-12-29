// TES3::NonDynamicData: an empty set of game data.
#include <string.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/game_setting.h>
#include <game/iterated_list.h>
#include <game/mesh_data.h>
#include <game/render_properties.h>
#include <game/stl_list.h>
#include <game/tes3_file.h>
#include <ni/NiNode.h>
#include <ni/NiWireframeProperty.h>

// Only its reference count matters here; it has no header of its own yet.
class NiSourceTexture : public NiRefObject {};

const int OBJECT_MAP_SIZE = 2048;
const int DIALOGUE_MAP_SIZE = 256;

NonDynamicData::NonDynamicData() {
    m_uiActiveModCount = 0;
    m_pSaveGameDuringLoadSave = 0;
    m_cUnknownB374 = 0;
    m_bIsSavingOrLoading = false;
    m_bIsModifyingMasters = false;
    m_acUnknownB377[0] = 0;
    m_acUnknownB377[1] = 0;
    m_bUnknownB379 = false;
    m_bAllSavegameMastersMatchLoadOrder = true;
    g_pcAnimGroupListName = "DataHandlerList";
    m_pGameFiles = new StlList;
    memset(m_apActiveMods, 0, sizeof(m_apActiveMods));
    m_pObjects = new ReferenceList((Cell*)1);
    m_pSpells = new ReferenceList(0);
    m_pMeshData = new MeshData;
    g_pcAnimGroupListName = "dh cell List";
    m_pCells = new StlList;
    m_pAllObjectsById = new ObjectMapContainer(OBJECT_MAP_SIZE);
    m_pAllDialoguesById = new ObjectMapContainer(DIALOGUE_MAP_SIZE);
    m_ppGameSettings = (GameSetting**)new GameSettingTable;
    g_pcAnimGroupListName = "dh race List";
    m_pRaces = new IteratedList;
    g_pcAnimGroupListName = "dh region List";
    m_pRegions = new IteratedList;
    g_pcAnimGroupListName = "dh birthsign List";
    m_pBirthsigns = new IteratedList;
    g_pcAnimGroupListName = "dh startscript List";
    m_pStartScripts = new IteratedList;
    g_pcAnimGroupListName = "dh class List";
    m_pClasses = new IteratedList;
    g_pcAnimGroupListName = "dh script List";
    m_pScripts = new IteratedList;
    g_pcAnimGroupListName = "dh faction List";
    m_pFactions = new IteratedList;
    g_pcAnimGroupListName = "dh sound List";
    m_pSounds = new IteratedList;
    g_pcAnimGroupListName = "dh soundGen List";
    m_pSoundGenerators = new IteratedList;
    g_pcAnimGroupListName = "dh global List";
    m_pGlobals = new IteratedList;
    g_pcAnimGroupListName = "dh dialogue List";
    m_pDialogues = new IteratedList;
    g_pcAnimGroupListName = "dh land texture List";
    m_pLandTextures = new IteratedList;
    memset(m_aspBaseSkeletons, 0, sizeof(m_aspBaseSkeletons));
    memset(m_apBaseAnimations, 0, sizeof(m_apBaseAnimations));
    memset(m_apBaseAnimationGroups, 0, sizeof(m_apBaseAnimationGroups));
    memset(m_aspBaseBeastSkeletons, 0, sizeof(m_aspBaseBeastSkeletons));
    memset(m_apBaseBeastAnimations, 0, sizeof(m_apBaseBeastAnimations));
    memset(m_apBaseBeastAnimationGroups, 0, sizeof(m_apBaseBeastAnimationGroups));
    g_pcAnimGroupListName = "dh light List";
    m_pLights = new StlList;
    int i;
    for (i = 0; i < SKILL_COUNT; i++) m_akSkills[i].m_iSkill = i;
    for (i = 0; i < 143; i++) m_akMagicEffects[i].m_iID = i;
    m_spCollisionWireframeProperty = (NiWireframeProperty*)new FlagProperty;
    ((FlagProperty*)m_spCollisionWireframeProperty.m_pObject)->SetName("Handler Collision WireframeProperty");
    m_spCollisionWireframeProperty->SetWireframe(true);
    m_pPlayerSaveGame = 0;
    m_pInitiallyLoadedObjects = new IteratedList;
    m_pLastLoadedOrSavedGame = 0;
}
