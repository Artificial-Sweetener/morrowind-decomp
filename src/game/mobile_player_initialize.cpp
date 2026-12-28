// MobilePlayer::Initialize: puts the player and the first-person body into the
// world, for a new game or from a save.
#include <float.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/faction.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/node_transform.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/util.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

extern float g_fInteriorLowestZ;      // 0x007b217c
// Where the last cell change put the player. Working name.
extern NiPoint3 g_kLastCellChangePosition;   // 0x007d1580

// Without a base object it is a new game. With one, pBase is the player's
// instance from the save, whose inventory the record takes over.
void MobilePlayer::Initialize(Object* pBase) {   // 0x00565f70
    NonDynamicData* pData = g_pDataHandler->m_pNonDynamicData;
    NPC* pPlayer;
    if (!pBase) {
        pPlayer = (NPC*)pData->ResolveObject("Player");
        if (!pPlayer) ReportError("No %s NPC in the loaded files.\r\n", "Player");
        if (pPlayer->m_kObjectType.Get() != OBJECT_TYPE_NPC) ReportError("The %s object is not an NPC.\r\n", "Player");
    } else {
        pPlayer = (NPC*)((Actor*)pBase)->GetBaseActor();
        pPlayer->m_kInventory.CopyFrom(&((Actor*)pBase)->m_kInventory);
    }
    pPlayer->FreeAIPackages();

    m_pFirstPerson = new NPC;
    m_pFirstPerson->FreeAIPackages();
    m_pFirstPerson->SetOwningCollection(pPlayer->GetOwningCollection());

    NiPoint3 kPosition = NiPoint3::ZERO;
    NiPoint3 kOrientation = NiPoint3::ZERO;
    Reference* pReference = pData->m_pPlayerSaveGame;
    if (pReference) {
        kPosition = pReference->m_kPosition;
        kOrientation.z = pReference->m_kOrientation.z;
    } else {
        kPosition = NODE_TRANSFORM(g_pWorldController->m_kWorldCamera.m_spCameraRoot)->m_kLocalPosition;
    }

    m_pFirstPerson->Copy(pPlayer, 1);
    m_pFirstPerson->SetID("Player1stPerson");
    m_pFirstPerson->m_kInventory.RemoveAll();
    m_pFirstPerson->SetModelPath(g_szEmptyString);
    if (!pReference) {
        pReference = pData->CreateReferenceWithModel(pPlayer, kPosition, kOrientation, false, 0);
        pData->m_pPlayerSaveGame = pReference;
    }
    m_pFirstPersonReference = new Reference;
    m_pFirstPersonReference->SetMobile(this);
    m_pFirstPersonReference->m_kPosition = pReference->m_kPosition;
    m_pFirstPersonReference->m_kOrientation = pReference->m_kOrientation;
    SetReference((BaseObject*)pReference);
    m_pReference->SetMobile(this);
    m_pReference->EnsureScriptDataIsInstanced();
    if (m_pSavedAnimationState) {
        AnimationStateAttachment* pState = m_pFirstPersonReference->GetAttachedAnimationStateAttachment();
        if (!pState) pState = m_pFirstPersonReference->AddAnimationStateAttachment();
        pState->m_cAnimGroup = m_pSavedAnimationState->m_cAnimGroup;
        pState->m_fTiming = m_pSavedAnimationState->m_fTiming;
        ::operator delete(m_pSavedAnimationState);
        m_pSavedAnimationState = 0;
    }
    pData->CreateReferenceWithModel(m_pFirstPerson, kPosition, kOrientation, false, m_pFirstPersonReference);
    m_pReference->GetSceneGraphNode()->SetAppCulled(true);
    SetupCameras();
    if (!GetActorBit(MOBILE_BIT_STATS_LOADED)) {
        m_iTelekinesis = 0;
        m_fNightEye = 0.0f;
        m_iDetectKeyDistance = 0;
        m_iDetectEnchantmentDistance = 0;
        m_iDetectAnimalDistance = 0;
    }
    m_cUnknown5BC = 1;
    if (pPlayer->GetFaction()) {
        Faction* pFaction = pPlayer->GetFaction();
        pFaction->m_uiPlayerMembershipFlags |= 1;
        pPlayer->GetFaction()->SetPlayerRank(pPlayer->m_ucFactionRank);
    }
    g_pDataHandler->UpdateCurrentCell();
    g_fInteriorLowestZ = -FLT_MAX;
    g_kLastCellChangePosition.x = 0.0f;
    g_kLastCellChangePosition.y = 0.0f;
    g_kLastCellChangePosition.z = 0.0f;
}
