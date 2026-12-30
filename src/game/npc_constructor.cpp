// Default values for an NPC record before its linked objects are resolved.
#include <stdlib.h>
#include <string.h>
#include <game/npc.h>
#include <game/object_type.h>
#include <game/tes3_file.h>
#include <game/util.h>

NPC::NPC() {
    PhysicalObject::SetID(0);
    m_pcModel = 0;
    m_pcName = 0;
    m_pScript = 0;
    TES3_SetStringSlot(&m_pcModel, 0);
    TES3_SetStringSlot(&m_pcName, 0);
    m_pScript = 0;

    NPCStats* pStats = (NPCStats*)&m_sLevel;
    // Barter gold immediately follows the stats in the record.
    memset(pStats, 0, sizeof(NPCStats) + sizeof(m_iBarterGold));
    // The five IDs share one allocation, released through the race ID.
    m_pLinkedObjectIDs = new NPCLinkedObjectIDs;
    m_pLinkedObjectIDs->m_pcRaceID = (char*)calloc(5, 32);
    m_pLinkedObjectIDs->m_pcClassID = m_pLinkedObjectIDs->m_pcRaceID + 32;
    m_pLinkedObjectIDs->m_pcFactionID = m_pLinkedObjectIDs->m_pcRaceID + 64;
    m_pLinkedObjectIDs->m_pcHeadID = m_pLinkedObjectIDs->m_pcRaceID + 96;
    m_pLinkedObjectIDs->m_pcHairID = m_pLinkedObjectIDs->m_pcRaceID + 128;
    pStats->m_sLevel = 1;
    m_cBaseDisposition = 50;

    AIConfig* pAI = &m_kAIConfig;
    memset(pAI, 0, sizeof(AIConfig));
    m_kAIConfig.m_ucFight = 30;
    m_kAIConfig.m_ucFlee = 30;
    pAI->m_sHello = 30;
    m_kAIConfig.m_ucAlarm = 0;
    g_pcAnimGroupListName = "npc AIpack List";
    m_pAIPackageList = new IteratedList;
    m_pRace = 0;
    m_pClass = 0;
    m_pFaction = 0;
    m_pHead = 0;
    m_pHair = 0;
    m_kObjectType.m_iType = OBJECT_TYPE_NPC;
    SetSharedStrings(true);
}
