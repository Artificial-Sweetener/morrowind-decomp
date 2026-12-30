// TES3::MobileActor: the crimes it committed and those it saw, and picking
// things up, which can be theft.
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <string.h>
#include <game/actor.h>
#include <game/attack_state.h>
#include <game/crime_event.h>
#include <game/faction.h>
#include <game/global_variable.h>
#include <game/inventory_gold.h>
#include <game/item_data.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/string_buffer.h>
#include <game/world_controller.h>

// Defined here because the functions below inline it.
CrimeEvent::~CrimeEvent() {   // 0x0051f580
    if (m_pWitnesses) {
        m_pWitnesses->RemoveAll();
        delete m_pWitnesses;
        m_pWitnesses = 0;
    }
}

void MobileActor::WitnessCrime(CrimeEvent kEvent) {   // 0x00521dc0
    AsStdList(m_kWitnessedCrimes).push_back(kEvent);
}

// Tells the witnesses about each crime; a witness reaction only the first one.
void MobileActor::ProcessCommittedCrimes() {   // 0x00521eb0
    std::list<CrimeEvent>& kCrimes = AsStdList(m_kCommittedCrimes);
    while (kCrimes.size() != 0) {
        CrimeEvent kCrime = kCrimes.front();
        switch (kCrime.m_iType) {
        case CRIME_TYPE_WITNESS_REACTION:
            g_pWorldController->m_pMobManager->GetProcessManager()->SinglecastMessage(kCrime);
            break;
        case CRIME_TYPE_ATTACK:
        case CRIME_TYPE_KILLING:
        case CRIME_TYPE_PICKPOCKET:
        case CRIME_TYPE_THEFT:
        case CRIME_TYPE_TRESPASS:
        case CRIME_TYPE_WEREWOLF:
            g_pWorldController->m_pMobManager->GetProcessManager()->MulticastMessage(kCrime);
            break;
        }
        kCrimes.pop_front();
    }
}

void __cdecl UI_ShowNotice(const char* pcText, int iA, int iB);   // 0x005f90c0: working name

const int GMST_sWerewolfAlarmMessage = 0x251;

// Accessors that the original inlines. Working names.
static inline int GetType(MobileActor* pMobile) { return pMobile->m_cActorType; }
static inline IteratedList* GetFriends(MobileActor* pMobile) { return &pMobile->m_kListFriendlyActors; }
static inline void AddCrime(std::list<CrimeEvent>& kCrimes, const CrimeEvent& kCrime) { kCrimes.insert(kCrimes.end(), kCrime); }

// Deals with every crime this actor saw. One by the player or a friend of the
// player becomes a witness reaction, which joins the end of the same list. In a
// reaction m_pCriminal is the crime's victim (for a killing the criminal) and
// m_pVictim the player. An actor that is attacked by anyone else calls its allies,
// and a creature always does.
void MobileActor::ProcessCrimes() {   // 0x00522040
    while (((std::list<CrimeEvent>&)m_kWitnessedCrimes).size() != 0) {
        CrimeEvent kCrime = ((std::list<CrimeEvent>&)m_kWitnessedCrimes).front();
        // Nobody minds a crime against a creature that is not a friend.
        if (kCrime.m_pVictim && !GetFriends(this)->Contains(kCrime.m_pVictim) && GetType(kCrime.m_pVictim) == ACTOR_TYPE_CREATURE) {
            ((std::list<CrimeEvent>&)m_kWitnessedCrimes).pop_front();
            continue;
        }
        MobileActor* pPlayer = g_pWorldController->GetMobilePlayer();
        MobileActor* pCriminal = kCrime.m_pCriminal;
        // Nobody knows who the werewolf is before the player is known as one.
        switch (kCrime.m_iType) {
        case CRIME_TYPE_ATTACK: {
            bool bPlayersFriend = GetFriends(pPlayer)->Contains(kCrime.m_pCriminal);
            if (bPlayersFriend && GetType(this)
                && (!pCriminal->GetFlagWerewolf()
                    || (GetType(pCriminal) == ACTOR_TYPE_PLAYER && g_pWorldController->GetMobilePlayer()->IsKnownWerewolf()))) {
                CrimeEvent kReaction;
                kReaction.m_pCriminal = kCrime.m_pVictim;
                kReaction.m_fTimestamp = kCrime.m_fTimestamp;
                kReaction.m_iType = CRIME_TYPE_WITNESS_REACTION;
                *(NiPoint3*)kReaction.m_afPosition = *GetReferencePosition();
                kReaction.m_strBountyKey = "attack";
                kReaction.m_pVictimFaction = kCrime.m_pVictimFaction;
                kReaction.m_pVictim = pPlayer;
                AddCrime((std::list<CrimeEvent>&)m_kWitnessedCrimes, kReaction);
            }
            if (this == kCrime.m_pVictim && (!bPlayersFriend || !GetType(this)) && !m_cUnknown224) {
                AlertAlliesAgainst(this, pCriminal);
            }
            break;
        }
        case CRIME_TYPE_KILLING:
            if (GetFriends(pPlayer)->Contains(kCrime.m_pCriminal) && GetType(this)
                && (!pCriminal->GetFlagWerewolf()
                    || (GetType(pCriminal) == ACTOR_TYPE_PLAYER && g_pWorldController->GetMobilePlayer()->IsKnownWerewolf()))) {
                CrimeEvent kReaction;
                kReaction.m_pCriminal = pCriminal;
                kReaction.m_fTimestamp = kCrime.m_fTimestamp;
                kReaction.m_iType = CRIME_TYPE_WITNESS_REACTION;
                *(NiPoint3*)kReaction.m_afPosition = *GetReferencePosition();
                kReaction.m_strBountyKey = "killing";
                kReaction.m_pVictimFaction = kCrime.m_pVictimFaction;
                kReaction.m_pVictim = pPlayer;
                AddCrime((std::list<CrimeEvent>&)m_kWitnessedCrimes, kReaction);
            }
            break;
        case CRIME_TYPE_THEFT:
            if (GetFriends(pPlayer)->Contains(kCrime.m_pCriminal) && GetType(this)) {
                CrimeEvent kReaction;
                kReaction.m_pCriminal = kCrime.m_pVictim;
                kReaction.m_fTimestamp = kCrime.m_fTimestamp;
                kReaction.m_iType = CRIME_TYPE_WITNESS_REACTION;
                *(NiPoint3*)kReaction.m_afPosition = *GetReferencePosition();
                kReaction.m_strBountyKey = "theft";
                kReaction.m_iStolenValue = kCrime.m_iStolenValue;
                kReaction.m_pVictimFaction = kCrime.m_pVictimFaction;
                kReaction.m_pStolenFrom = kCrime.m_pStolenFrom;
                kReaction.m_pVictim = pPlayer;
                AddCrime((std::list<CrimeEvent>&)m_kWitnessedCrimes, kReaction);
            }
            break;
        case CRIME_TYPE_PICKPOCKET:
            if (GetFriends(pPlayer)->Contains(kCrime.m_pCriminal) && GetType(this)) {
                CrimeEvent kReaction;
                kReaction.m_pCriminal = kCrime.m_pVictim;
                kReaction.m_fTimestamp = kCrime.m_fTimestamp;
                kReaction.m_iType = CRIME_TYPE_WITNESS_REACTION;
                *(NiPoint3*)kReaction.m_afPosition = *GetReferencePosition();
                kReaction.m_strBountyKey = "pickpocket";
                kReaction.m_pVictimFaction = kCrime.m_pVictimFaction;
                kReaction.m_pStolenFrom = kCrime.m_pStolenFrom;
                kReaction.m_pVictim = pPlayer;
                AddCrime((std::list<CrimeEvent>&)m_kWitnessedCrimes, kReaction);
            }
            break;
        case CRIME_TYPE_WEREWOLF:
            if (m_cActorType) {
                CrimeEvent kReaction;
                kReaction.m_pCriminal = kCrime.m_pVictim;
                kReaction.m_fTimestamp = kCrime.m_fTimestamp;
                kReaction.m_iType = CRIME_TYPE_WITNESS_REACTION;
                *(NiPoint3*)kReaction.m_afPosition = *GetReferencePosition();
                kReaction.m_strBountyKey = "werewolf";
                kReaction.m_pVictimFaction = kCrime.m_pVictimFaction;
                kReaction.m_pVictim = pPlayer;
                g_pWorldController->GetMobilePlayer()->SetKnownWerewolf(1);
                AddCrime((std::list<CrimeEvent>&)m_kWitnessedCrimes, kReaction);
                UI_ShowNotice((const char*)g_pWorldController->GetGameSettingValue(GMST_sWerewolfAlarmMessage), 0, 1);
            }
            break;
        case CRIME_TYPE_TRESPASS:
            if (GetFriends(pPlayer)->Contains(kCrime.m_pCriminal) && GetType(this)) {
                CrimeEvent kReaction;
                kReaction.m_pCriminal = kCrime.m_pVictim;
                kReaction.m_fTimestamp = kCrime.m_fTimestamp;
                kReaction.m_iType = CRIME_TYPE_WITNESS_REACTION;
                *(NiPoint3*)kReaction.m_afPosition = *GetReferencePosition();
                kReaction.m_strBountyKey = "trespass";
                kReaction.m_pVictimFaction = kCrime.m_pVictimFaction;
                kReaction.m_pVictim = pPlayer;
                AddCrime((std::list<CrimeEvent>&)m_kWitnessedCrimes, kReaction);
            }
            break;
        case CRIME_TYPE_WITNESS_REACTION:
            ReactToCrime(kCrime);
            break;
        }
        ((std::list<CrimeEvent>&)m_kWitnessedCrimes).pop_front();
    }
}

// What was stolen while a menu is open; the menu reports it when it closes.
// Working names.
extern BaseObject* g_pMenuTheftOwner;   // 0x007d2054
extern float g_fMenuTheftValue;         // 0x007d2078
extern bool g_bMenuTheft;               // 0x007d207c

// Working names.
static inline int GetOwnerType(ItemData* pItemData) { return ((BaseObject*)pItemData->m_pOwner)->m_kObjectType.Get(); }

static inline ProcessManager* GetProcessManager(MobManager* pManager) { return pManager->m_pProcessManager; }

static inline BaseObject* GetBaseNPC(NPCInstance* pInstance) { return (BaseObject*)pInstance->m_pNPC; }

static inline Actor* GetActorOf(MobileActor* pMobile) { return !pMobile->m_pReference ? 0 : (Actor*)pMobile->m_pReference->m_pBaseObject; }

static inline bool IsGold(BaseObject* pObject) {
    bool bGold = false;
    for (int i = 0; i < 5 && !bGold; i++) {
        if (pObject == g_akGoldPiles[i].m_pObject) bGold = true;
    }
    return bGold;
}

// Whether the player may not take what has this owner.
static inline bool IsTheft(ItemData* pItemData) {
    Actor* pPlayer = GetActorOf(g_pWorldController->GetMobilePlayer());
    if (((BaseObject*)pItemData->m_pOwner)->m_kObjectType.Get() == OBJECT_TYPE_NPC && pItemData->m_pOwner != GetBaseNPC((NPCInstance*)pPlayer)) {
        // An NPC's property is free while its global variable is set.
        GlobalVariable* pPermission = (GlobalVariable*)pItemData->m_pRequirement;
        if (!pPermission || pPermission->m_fValue == 0.0f) return true;
    } else if (((BaseObject*)pItemData->m_pOwner)->m_kObjectType.Get() == OBJECT_TYPE_FACTION) {
        // A faction's is for members of a high enough rank.
        Faction* pFaction = (Faction*)pItemData->m_pOwner;
        if (!pFaction || !pFaction->GetPlayerJoined() || (int)pItemData->m_pRequirement > pFaction->GetEffectivePlayerRank()) return true;
    }
    return false;
}

// Adds the item to the inventory and sets the count it stands for. Taking what
// someone else owns is a crime; with a menu open it is only noted down.
void MobileActor::PickUpItem(Reference* pReference, int* piCount) {   // 0x0052c010
    BaseObject* pObject = pReference->m_pBaseObject;
    ItemData* pItemData = pReference->GetAttachedItemData();
    if (pItemData) {
        if (pItemData->m_pOwner && IsTheft(pItemData)) {
            if (!g_pWorldController->m_bFlagMenuMode) {
                CrimeEvent kCrime;
                kCrime.m_pCriminal = this;
                kCrime.m_fTimestamp = (float)timeGetTime();
                kCrime.m_iType = CRIME_TYPE_THEFT;
                *(NiPoint3*)kCrime.m_afPosition = *GetReferencePosition();
                kCrime.m_strBountyKey = "theft";
                kCrime.m_iStolenValue = pObject->GetValue();
                kCrime.m_pVictim = this;
                // The same either way.
                if (((BaseObject*)pItemData->m_pOwner)->m_kObjectType.Get() == OBJECT_TYPE_NPC) kCrime.m_pStolenFrom = (Actor*)pItemData->m_pOwner;
                else kCrime.m_pStolenFrom = (Actor*)pItemData->m_pOwner;
                if (GetOwnerType(pItemData) == OBJECT_TYPE_FACTION) kCrime.m_pVictimFaction = (Faction*)pItemData->m_pOwner;
                else kCrime.m_pVictimFaction = ((Object*)pItemData->m_pOwner)->GetFaction();
                if (GetProcessManager(g_pWorldController->m_pMobManager)->DetectPresence(kCrime.m_pCriminal, true)) {
                    GetProcessManager(g_pWorldController->m_pMobManager)->CheckAlarmRadius(kCrime.m_pVictim, kCrime.m_pWitnesses);
                }
                if (kCrime.m_pWitnesses->m_uiCount) ((std::list<CrimeEvent>*)&m_kCommittedCrimes)->push_back(kCrime);
            } else {
                g_bMenuTheft = true;
                g_fMenuTheftValue += pObject->GetValue();
                g_pMenuTheftOwner = (BaseObject*)pItemData->m_pOwner;
                g_pMenuTheftOwner = (BaseObject*)pItemData->m_pOwner;   // as in the original
            }
            // Gold is never marked as stolen, and nothing is once this actor is dying.
            bool bGold = IsGold(pObject);
            if (m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DEAD && m_kActionData.m_ucAnimStateAttack != ATTACK_STATE_DYING && !bGold) {
                ((PhysicalObject*)pObject)->AddStolenFlag((BaseObject*)pItemData->m_pOwner);
            }
        }
        pItemData->m_pOwner = 0;
        pItemData->m_pRequirement = 0;
    }

    // A pile of gold counts for as many coins as it stands for.
    char* pcID = g_kThreadSafeStringBuffer.Get();
    sprintf(pcID, "%s", pObject->GetObjectID());
    if (!strnicmp(pcID, "Gold_", 5)) {
        for (int i = 1; i < 5; i++) {
            if (!stricmp(pcID, g_akGoldPiles[i].m_pcID)) {
                if (!pItemData) {
                    *piCount = g_akGoldPiles[i].m_iValue;
                } else {
                    *piCount = pItemData->m_iCount;
                    if (!pItemData->m_pScript) {
                        pReference->ClearAttachedItemData();
                        delete pItemData;
                    }
                }
                break;
            }
        }
    } else if (pItemData && IsItemDataStackable(pReference->GetAttachedItemData(), pReference->m_pBaseObject, false)) {
        *piCount = pItemData->m_iCount;
        pReference->ClearAttachedItemData();
        delete pItemData;
    }
    GetActorOf(this)->m_kInventory.AddItemByReference(this, pReference, piCount);
}
