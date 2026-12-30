// An NPC's werewolf body, equipment and AI packages.
#include <string.h>
#include <game/actor.h>
#include <game/ai_config.h>
#include <game/ai_planner.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/magic_instance.h>
#include <game/mob_manager.h>
#include <game/mobile_active.h>
#include <game/node_transform.h>
#include <game/npc.h>
#include <game/reference.h>
#include <game/util.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

static inline NPC* GetBaseNPC(Actor* pActor) {
    return ((NPCInstance*)pActor)->m_pNPC;
}

void MobileNPC::ChangeWerewolf(bool bWerewolf) {
    MobileActor::ChangeWerewolf(bWerewolf);
    Reference* pReference = m_pReference;
    NiNode* pOldNode = pReference->m_spSceneNode;
    NiNode* pParent = 0;
    bool bActive = IsActiveInline();
    if (pOldNode) {
        pParent = NODE_TRANSFORM(pOldNode)->m_pParent;
        pReference->ResetVisualNode(0);
    }
    if (this != g_pWorldController->GetMobilePlayer()) {
        g_pWorldController->m_pMagicInstanceController->ProcessHour();
        g_pWorldController->m_pMagicInstanceController->ProcessHour();
        g_pWorldController->m_pMagicInstanceController->ProcessHour();
    }

    BaseObject* pRobe = g_pDataHandler->GetNonDynamicData()->ResolveObject("WerewolfRobe");
    if (!pRobe) ReportWarning("'WerewolfRobe' clothing not found.");
    if (bWerewolf) {
        if (pRobe) {
            m_pNPCInstance->AddItem(pRobe, 1, 0);
            m_pNPCInstance->EquipItem(pRobe, 0, 0, 0);
        }
        if (m_cActorType == ACTOR_TYPE_PLAYER)
            GetBaseNPC(m_pNPCInstance)->SetModelPath("Wolf\\Skin.nif");
        else
            GetBaseNPC(m_pNPCInstance)->SetModelPath("Wolf\\SkinNPC.nif");
    } else {
        m_pNPCInstance->RemoveOneItem(pRobe);
        GetBaseNPC(m_pNPCInstance)->SetModelPath(g_szEmptyString);
    }
    if (pParent && pOldNode) {
        NiNode* pNode = m_pReference->GetSceneGraphNode();
        pParent->AttachChild(pNode, true);
        pNode->UpdateEffects();
        pNode->UpdateProperties();
        pParent->Update(0.0f, false, true);
    }
    if (m_cActorType != ACTOR_TYPE_PLAYER) {
        if (bActive) EnterLeaveSimulation(true);
        g_pWorldController->m_pMobManager->AddMob(m_pReference);
    }

    IteratedList* pFriends = GetFriendlyActorList();
    if (pFriends) {
        for (IteratedList::Node* pNode = pFriends->GetFirst(); pNode; pNode = pFriends->GetNext()) {
            MobileActor* pFriend = (MobileActor*)pNode->m_pData;
            if (pFriend && pFriend != this) {
                AIFollowConfig* pConfig = (AIFollowConfig*)pFriend->GetActorBase()->GetAIPackageConfig();
                if (pConfig) {
                    // Only escorts and followers of the player get a new wander package.
                    int iType = pConfig->m_iType;
                    if (iType == AI_CONFIG_ESCORT) {
                        if (((NPCInstance*)g_pWorldController->GetMobilePlayer()->m_pNPCInstance)->m_pNPC != pConfig->m_pTarget) goto remove;
                    } else if (iType == AI_CONFIG_FOLLOW) {
                        if (((NPCInstance*)g_pWorldController->GetMobilePlayer()->m_pNPCInstance)->m_pNPC != pConfig->m_pTarget) goto remove;
                    } else {
                        goto remove;
                    }
                    AIWanderConfig* pWander = new AIWanderConfig;
                    pWander->m_iType = AI_CONFIG_WANDER;
                    pWander->m_sDistance = 0;
                    pWander->m_ucDuration = 0;
                    pWander->m_ucTimeOfDay = 0;
                    pWander->m_bReset = true;
                    memset(pWander->m_aucIdles, 0, sizeof(pWander->m_aucIdles));
                    memset(pWander->m_aucIdles, 25, 4);
                    Reference* pRef = pFriend->m_pReference;
                    pFriend->GetActorBase()->SetAIPackage((int)pWander, pRef);
                }
            remove:
                pFriends->RemoveNode(pNode);
                // Reset the cursor before the loop advances to the next node.
                pFriends->GetFirst();
            }
        }
    }
    if (this != g_pWorldController->GetMobilePlayer()) {
        Reference* pRef = m_pReference;
        GetActorBase()->SetAIPackage(0, pRef);
    }
    if (this == g_pWorldController->GetMobilePlayer() && !g_pWorldController->GetMobilePlayer()->IsKnownWerewolf()) {
        ProcessManager* pProcess = g_pWorldController->m_pMobManager->m_pProcessManager;
        IteratedList* pPlanners = &pProcess->m_kAIPlanners;
        IteratedList::Node* pCursor = pPlanners->m_pCursor;
        for (IteratedList::Node* pNode = pPlanners->GetFirst(); pNode; pNode = pPlanners->GetNext()) {
            MobileActor* pActor = ((AIPlanner*)pNode->m_pData)->m_pMobileActor;
            if (pActor) {
                pActor->GetTargetActorList()->RemoveData(this);
                bool bReset = (pActor->m_uiActorFlags >> 20) & 1;
                if (bReset) pActor->ResetCombatState();
                if (pActor->GetFlagInCombat()) pActor->StopCombat(false);
            }
        }
        pPlanners->m_pCursor = pCursor;
        GetTargetActorList()->RemoveAll();
    }
}
