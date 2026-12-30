// Move nearby companions and the player through a cell transition.
#include <game/actor_animation_controller.h>
#include <game/ai_package.h>
#include <game/ai_planner.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/fader.h>
#include <game/item_data.h>
#include <game/iterated_list.h>
#include <game/mob_manager.h>
#include <game/mobile_active.h>
#include <game/region.h>
#include <game/script.h>
#include <game/shadow_manager.h>
#include <game/vector3.h>
#include <game/water_controller.h>
#include <game/weather_controller.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

extern NiPoint3 g_kLastCellChangePosition;
float GetDistance(const NiPoint3* pFrom, const NiPoint3* pTo);

// The cell change passes the five UI callback arguments with no menu.
bool UI_MapFrameUpdateMenu(class Element* pMenu, int, int, int, int);

// Declaring these methods on DataHandler changes the code of BodyPart::CreateNode.
class CellTransition : public DataHandler {
public:
    void EnterInteriorCell(Cell* pCell, Vector3* pPosition);   // 0x00489050: working name
    void EnterExteriorCell(Vector3* pPosition);                // 0x004897e0: working name
};

class MapController {
public:
    void RefreshMapMenu();   // 0x00420400
};

void CellChangeWithFollowers(Vector3 kPosition, Vector3 kOrientation, Cell* pCell) {
    NiPoint3& kPoint = *(NiPoint3*)&kPosition;
    g_pWorldController->m_pMobManager->RemoveProps();
    MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
    if (!pPlayer) return;

    g_pWorldController->SuspendFaders(true);
    if (g_pWorldController->m_pHitFader) g_pWorldController->m_pHitFader->FinishFade();

    IteratedList* pFriends = pPlayer->GetFriendlyActorList();
    IteratedList::Node* pCursor = pFriends->m_pCursor;
    for (IteratedList::Node* p = pFriends->GetFirst(); p; p = pFriends->GetNext()) {
        MobileActor* pFollower = (MobileActor*)p->m_pData;
        if (!pFollower || pFollower == pPlayer || !pFollower->IsActiveInline()) continue;
        AIPackage* pPackage = pFollower->m_pAIPlanner->GetActivePackage();
        if (pPackage && pPackage->m_iPackageType == AI_PACKAGE_ESCORT) continue;

        ItemData* pData = pFollower->m_pReference->GetAttachedItemData();
        int iIndex;
        if (pCell->IsInterior() && !pCell->BehavesAsExterior() && pData && pData->m_pScript &&
            ((Script*)pData->m_pScript)->GetLocalVarIndexAndType("stayOutside", &iIndex) == 's' &&
            pData->m_pVariables && pData->m_pVariables->m_psShortValues[iIndex] == 1) continue;

        const unsigned int uiCount = pFriends->GetCount();
        if (GetDistance(pFollower->GetReferencePosition(), pPlayer->GetReferencePosition()) < uiCount * 128.0f + 512.0f) {
            pCell->AddReference(pFollower->m_pReference);
            Reference* pReference = pFollower->m_pReference;
            NiNode* pRoot = pCell->GetOrCreatePickObjectsRoot();
            pRoot->AttachChild(pReference->GetSceneGraphNode(), true);
            pFollower->SetFootPoint(kPoint);
            pFollower->SetActorFlag40(true);
            pFollower->SetJumping(false);
            pFollower->m_uiActorFlags &= ~MOBILE_FLAG_LIT;
            g_pWorldController->m_ucForcedCollisions += 2;
            pFollower->RemoveWaterWalking();
        }
    }
    pFriends->m_pCursor = pCursor;

    Vector3 kOldPosition(pPlayer->m_pReference->m_kPosition);
    pPlayer->SetFootPoint(kPoint);
    const float fGroundZ = kPosition.z;
    pPlayer->m_fLastGroundZ = fGroundZ;
    pPlayer->SetJumping(false);
    if (pCell && pCell->IsInterior()) {
        ((CellTransition*)g_pDataHandler)->EnterInteriorCell(pCell, &kPosition);
        if (!pCell->BehavesAsExterior()) g_pWorldController->m_pWeatherController->DisableSky();
        else g_pWorldController->m_pWeatherController->EnableSky();
    } else {
        ((CellTransition*)g_pDataHandler)->EnterExteriorCell(&kPosition);
        g_pWorldController->m_pWeatherController->EnableSky();
    }
    pPlayer->SetFootPoint(*(NiPoint3*)&kOldPosition);
    pPlayer->SetPosition(&kPosition.x);
    pPlayer->SetFacing(kOrientation.z);

    NiMatrix3 kRotation(g_kIdentityMatrix);
    float& fFacing = kOrientation.z;
    while (fFacing > 3.1415927f) fFacing -= 6.2831855f;
    while (fFacing < -3.1415927f) fFacing += 6.2831855f;
    NiMatrix3 kPitch;
    if (fFacing >= 0.0f) kPitch.MakeXRotation(kOrientation.x - kOrientation.y);
    else kPitch.MakeXRotation(kOrientation.y + kOrientation.x);
    kRotation = kPitch * kRotation;
    pPlayer->GetAnimationController()->SetUnknown70(kRotation);
    pPlayer->UpdateVisuals();

    UI_MapFrameUpdateMenu(0, 0, 0, 0, 0);
    ((MapController*)g_pWorldController->m_pMapController)->RefreshMapMenu();
    if (g_pDataHandler->m_pWaterController) g_pDataHandler->m_pWaterController->MarkDirty();
    g_pWorldController->m_pMobManager->UpdatePlayerCamera();
    g_pWorldController->GetMobilePlayer()->RemoveWaterWalking();
    g_pWorldController->m_pMobManager->ClampAllActors();
    ((PlayerAnimationController*)g_pWorldController->GetMobilePlayer()->GetAnimationController())->UpdateCameraPosition();

    if (!g_pWorldController->m_pWeatherController->m_spSkyRoot->GetAppCulled()) {
        Region* pRegion = g_pDataHandler->GetCurrentCell()->GetRegion();
        if (g_pWorldController->m_pWeatherController->m_pLastActiveRegion != pRegion) {
            g_pWorldController->m_pWeatherController->m_pLastActiveRegion = pRegion;
            if (pRegion) {
                Region* pCurrentRegion = g_pDataHandler->GetCurrentCell()->GetRegion();
                g_pWorldController->m_pWeatherController->SwitchWeather(pCurrentRegion->m_iCurrentWeatherIndex, 1.0f);
            }
        }
    }
    MobilePlayer* pLocalPlayer = g_pWorldController->GetMobilePlayer();
    pLocalPlayer->m_uiActorFlags &= ~MOBILE_FLAG_LIT;
    g_pWorldController->GetMobilePlayer()->UpdateLighting();
    if (g_pWorldController->m_pShadowManager) g_pWorldController->m_pShadowManager->m_bRefresh = true;
    g_kLastCellChangePosition = kPoint;
    g_pWorldController->SuspendFaders(false);
    g_pDataHandler->m_pWorldObjectRoot->UpdateProperties();
    g_pDataHandler->m_pWorldObjectRoot->UpdateEffects();
    g_pDataHandler->m_pWorldPickObjectRoot->UpdateProperties();
    g_pDataHandler->m_pWorldPickObjectRoot->UpdateEffects();
}
