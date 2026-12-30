// The player's werewolf form and the stats to restore on changing back.
#include <windows.h>
#include <mmsystem.h>
#include <game/actor.h>
#include <game/ai_planner.h>
#include <game/crime_event.h>
#include <game/game_setting_ids.h>
#include <game/kill_counter.h>
#include <game/magic_instance.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/node_transform.h>
#include <game/reference.h>
#include <game/skill.h>
#include <game/ui.h>
#include <game/world_controller.h>
#include <ni/NiNode.h>

void UI_SetMultiFillBar(int iCurrent, int iMax, float fRed, float fGreen, float fBlue);   // 0x005f5410

// The werewolf settings used here, in the order of the game's setting table.
enum WerewolfSetting {
    GMST_fWereWolfStrength = 0x4D8,
    GMST_fWereWolfAgility = 0x4D9,
    GMST_fWereWolfEndurance = 0x4DA,
    GMST_fWereWolfSpeed = 0x4DB,
    GMST_fWereWolfHandToHand = 0x4DC,
    GMST_fWereWolfUnarmored = 0x4DD,
    GMST_fWereWolfAthletics = 0x4E1,
    GMST_fWereWolfHealth = 0x4E3,
    GMST_fWereWolfIntelligence = 0x4E6,
    GMST_fWereWolfWillpower = 0x4E7,
    GMST_fWereWolfPersonality = 0x4E8,
    GMST_fWereWolfLuck = 0x4E9,
    GMST_fWereWolfBlock = 0x4EA,
    GMST_fWereWolfArmorer = 0x4EB,
    GMST_fWereWolfMediumArmor = 0x4EC,
    GMST_fWereWolfHeavyArmor = 0x4ED,
    GMST_fWereWolfBluntWeapon = 0x4EE,
    GMST_fWereWolfLongBlade = 0x4EF,
    GMST_fWereWolfAxe = 0x4F0,
    GMST_fWereWolfSpear = 0x4F1,
    GMST_fWereWolfDestruction = 0x4F2,
    GMST_fWereWolfAlteration = 0x4F3,
    GMST_fWereWolfIllusion = 0x4F4,
    GMST_fWereWolfConjuration = 0x4F5,
    GMST_fWereWolfMysticism = 0x4F6,
    GMST_fWereWolfRestoration = 0x4F7,
    GMST_fWereWolfEnchant = 0x4F8,
    GMST_fWereWolfAlchemy = 0x4F9,
    GMST_fWereWolfSecurity = 0x4FA,
    GMST_fWereWolfSneak = 0x4FB,
    GMST_fWereWolfLightArmor = 0x4FC,
    GMST_fWereWolfShortBlade = 0x4FD,
    GMST_fWereWolfMarksman = 0x4FE,
    GMST_fWereWolfMercantile = 0x4FF,
    GMST_fWereWolfSpeechcraft = 0x500
};

// The bar helpers keep the current and base values in separate stack slots.
static inline void UpdateHealthBar(float fCurrent, float fBase) { UI_UpdateFillBar(g_idMenuStat_health_fillbar, fCurrent, fBase); }
static inline void UpdateFatigueBar(float fCurrent, float fBase) { UI_UpdateFillBar(g_idMenuStat_fatigue_fillbar, fCurrent, fBase); }
static inline void UpdateMagickaBar(float fCurrent, float fBase) { UI_UpdateFillBar(g_idMenuStat_magic_fillbar, fCurrent, fBase); }
static inline ProcessManager* GetProcessManager(MobManager* pManager) { return pManager->m_pProcessManager; }

void MobilePlayer::ChangeWerewolf(bool bWerewolf) {
    if (bWerewolf) {
        KillCounter* pCounter = g_pWorldController->m_pPlayerKills;
        pCounter->m_iWerewolfKills = 0;
        m_bWeaponReady = false;
        m_bCastReady = false;
    }
    GetActorBase()->UnequipAllItems(this);
    g_pWorldController->m_pMagicInstanceController->ProcessHour();
    g_pWorldController->m_pMagicInstanceController->ProcessHour();
    g_pWorldController->m_pMagicInstanceController->ProcessHour();

    if (bWerewolf) {
        // The WERE subrecord holds 38 floats. Slots 9 and 10 are untouched.
        if (!m_pfHumanStatsBackup) m_pfHumanStatsBackup = new float[38];
        m_pfHumanStatsBackup[1] = m_akAttributes[ATTRIBUTE_AGILITY].GetCurrent();
        m_pfHumanStatsBackup[2] = m_akAttributes[ATTRIBUTE_ENDURANCE].GetCurrent();
        m_pfHumanStatsBackup[4] = GetSkillValue(SKILL_HAND_TO_HAND);
        m_pfHumanStatsBackup[3] = m_akAttributes[ATTRIBUTE_SPEED].GetCurrent();
        m_pfHumanStatsBackup[0] = m_akAttributes[ATTRIBUTE_STRENGTH].GetCurrent();
        m_pfHumanStatsBackup[5] = GetSkillValue(SKILL_UNARMORED);
        m_pfHumanStatsBackup[6] = GetSkillValue(SKILL_ATHLETICS);
        m_pfHumanStatsBackup[7] = GetSkillValue(SKILL_ACROBATICS);
        m_pfHumanStatsBackup[11] = m_akAttributes[ATTRIBUTE_INTELLIGENCE].GetCurrent();
        m_pfHumanStatsBackup[12] = m_akAttributes[ATTRIBUTE_WILLPOWER].GetCurrent();
        m_pfHumanStatsBackup[13] = m_akAttributes[ATTRIBUTE_PERSONALITY].GetCurrent();
        m_pfHumanStatsBackup[14] = m_akAttributes[ATTRIBUTE_LUCK].GetCurrent();
        m_pfHumanStatsBackup[15] = GetSkillValue(SKILL_BLOCK);
        m_pfHumanStatsBackup[16] = GetSkillValue(SKILL_ARMORER);
        m_pfHumanStatsBackup[17] = GetSkillValue(SKILL_MEDIUM_ARMOR);
        m_pfHumanStatsBackup[18] = GetSkillValue(SKILL_HEAVY_ARMOR);
        m_pfHumanStatsBackup[19] = GetSkillValue(SKILL_BLUNT_WEAPON);
        m_pfHumanStatsBackup[20] = GetSkillValue(SKILL_LONG_BLADE);
        m_pfHumanStatsBackup[21] = GetSkillValue(SKILL_AXE);
        m_pfHumanStatsBackup[22] = GetSkillValue(SKILL_SPEAR);
        m_pfHumanStatsBackup[23] = GetSkillValue(SKILL_DESTRUCTION);
        m_pfHumanStatsBackup[24] = GetSkillValue(SKILL_ALTERATION);
        m_pfHumanStatsBackup[25] = GetSkillValue(SKILL_ILLUSION);
        m_pfHumanStatsBackup[26] = GetSkillValue(SKILL_CONJURATION);
        m_pfHumanStatsBackup[27] = GetSkillValue(SKILL_MYSTICISM);
        m_pfHumanStatsBackup[28] = GetSkillValue(SKILL_RESTORATION);
        m_pfHumanStatsBackup[29] = GetSkillValue(SKILL_ENCHANT);
        // The original saves Spear twice.
        m_pfHumanStatsBackup[22] = GetSkillValue(SKILL_SPEAR);
        m_pfHumanStatsBackup[30] = GetSkillValue(SKILL_ALCHEMY);
        m_pfHumanStatsBackup[31] = GetSkillValue(SKILL_SECURITY);
        m_pfHumanStatsBackup[32] = GetSkillValue(SKILL_SNEAK);
        m_pfHumanStatsBackup[33] = GetSkillValue(SKILL_LIGHT_ARMOR);
        m_pfHumanStatsBackup[34] = GetSkillValue(SKILL_SHORT_BLADE);
        m_pfHumanStatsBackup[35] = GetSkillValue(SKILL_MARKSMAN);
        m_pfHumanStatsBackup[36] = GetSkillValue(SKILL_MERCANTILE);
        m_pfHumanStatsBackup[37] = GetSkillValue(SKILL_SPEECHCRAFT);
        m_pfHumanStatsBackup[8] = m_kHealth.GetBase();

        m_akAttributes[ATTRIBUTE_AGILITY].SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfAgility), false);
        UI_UpdatePlayerAttribute(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfAgility), ATTRIBUTE_AGILITY);
        m_akAttributes[ATTRIBUTE_ENDURANCE].SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfEndurance), false);
        UI_UpdatePlayerAttribute(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfEndurance), ATTRIBUTE_ENDURANCE);
        GetSkillStatistic(SKILL_HAND_TO_HAND)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfHandToHand), false);
        m_akAttributes[ATTRIBUTE_STRENGTH].SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfStrength), false);
        UI_UpdatePlayerAttribute(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfStrength), ATTRIBUTE_STRENGTH);
        m_akAttributes[ATTRIBUTE_SPEED].SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfSpeed), false);
        UI_UpdatePlayerAttribute(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfSpeed), ATTRIBUTE_SPEED);
        GetSkillStatistic(SKILL_UNARMORED)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfUnarmored), false);
        GetSkillStatistic(SKILL_ATHLETICS)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfAthletics), false);
        m_akAttributes[ATTRIBUTE_INTELLIGENCE].SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfIntelligence), false);
        UI_UpdatePlayerAttribute(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfIntelligence), ATTRIBUTE_INTELLIGENCE);
        m_akAttributes[ATTRIBUTE_WILLPOWER].SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfWillpower), false);
        UI_UpdatePlayerAttribute(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfWillpower), ATTRIBUTE_WILLPOWER);
        m_akAttributes[ATTRIBUTE_PERSONALITY].SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfPersonality), false);
        UI_UpdatePlayerAttribute(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfPersonality), ATTRIBUTE_PERSONALITY);
        m_akAttributes[ATTRIBUTE_LUCK].SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfLuck), false);
        UI_UpdatePlayerAttribute(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfLuck), ATTRIBUTE_LUCK);
        GetSkillStatistic(SKILL_BLOCK)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfBlock), false);
        GetSkillStatistic(SKILL_ARMORER)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfArmorer), false);
        GetSkillStatistic(SKILL_MEDIUM_ARMOR)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfMediumArmor), false);
        GetSkillStatistic(SKILL_HEAVY_ARMOR)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfHeavyArmor), false);
        GetSkillStatistic(SKILL_BLUNT_WEAPON)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfBluntWeapon), false);
        GetSkillStatistic(SKILL_LONG_BLADE)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfLongBlade), false);
        GetSkillStatistic(SKILL_AXE)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfAxe), false);
        GetSkillStatistic(SKILL_SPEAR)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfSpear), false);
        GetSkillStatistic(SKILL_DESTRUCTION)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfDestruction), false);
        GetSkillStatistic(SKILL_ALTERATION)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfAlteration), false);
        GetSkillStatistic(SKILL_ILLUSION)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfIllusion), false);
        GetSkillStatistic(SKILL_CONJURATION)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfConjuration), false);
        GetSkillStatistic(SKILL_MYSTICISM)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfMysticism), false);
        GetSkillStatistic(SKILL_RESTORATION)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfRestoration), false);
        GetSkillStatistic(SKILL_ENCHANT)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfEnchant), false);
        GetSkillStatistic(SKILL_ALCHEMY)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfAlchemy), false);
        GetSkillStatistic(SKILL_SECURITY)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfSecurity), false);
        GetSkillStatistic(SKILL_SNEAK)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfSneak), false);
        GetSkillStatistic(SKILL_LIGHT_ARMOR)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfLightArmor), false);
        GetSkillStatistic(SKILL_SHORT_BLADE)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfShortBlade), false);
        GetSkillStatistic(SKILL_MARKSMAN)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfMarksman), false);
        GetSkillStatistic(SKILL_MERCANTILE)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfMercantile), false);
        GetSkillStatistic(SKILL_SPEECHCRAFT)->SetCurrentCapped(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfSpeechcraft), false);

        CalcDerivedStats(0);
        UI_UpdateStatsPane();
        m_kHealth.SetBaseAndCurrent(g_pWorldController->GetFloatGameSetting(GMST_fWereWolfHealth) * m_kHealth.GetBase());
        m_kHealth.SetCurrentCapped(m_kHealth.GetBase(), false);
        UpdateHealthBar(m_kHealth.GetCurrent(), m_kHealth.GetBase());
        m_kFatigue.SetCurrentCapped(m_kFatigue.GetBase(), false);
        UpdateFatigueBar(m_kFatigue.GetCurrent(), m_kFatigue.GetBase());
        m_kMagicka.SetCurrentCapped(m_kMagicka.GetBase(), false);
        UpdateMagickaBar(m_kMagicka.GetCurrent(), m_kMagicka.GetBase());
    } else {
        m_akAttributes[ATTRIBUTE_AGILITY].SetCurrentCapped(m_pfHumanStatsBackup[1], false);
        UI_UpdatePlayerAttribute(m_pfHumanStatsBackup[1], ATTRIBUTE_AGILITY);
        m_akAttributes[ATTRIBUTE_ENDURANCE].SetCurrentCapped(m_pfHumanStatsBackup[2], false);
        UI_UpdatePlayerAttribute(m_pfHumanStatsBackup[2], ATTRIBUTE_ENDURANCE);
        GetSkillStatistic(SKILL_HAND_TO_HAND)->SetCurrentCapped(m_pfHumanStatsBackup[4], false);
        m_akAttributes[ATTRIBUTE_SPEED].SetCurrentCapped(m_pfHumanStatsBackup[3], false);
        UI_UpdatePlayerAttribute(m_pfHumanStatsBackup[3], ATTRIBUTE_SPEED);
        m_akAttributes[ATTRIBUTE_STRENGTH].SetCurrentCapped(m_pfHumanStatsBackup[0], false);
        UI_UpdatePlayerAttribute(m_pfHumanStatsBackup[0], ATTRIBUTE_STRENGTH);
        GetSkillStatistic(SKILL_UNARMORED)->SetCurrentCapped(m_pfHumanStatsBackup[5], false);
        GetSkillStatistic(SKILL_ATHLETICS)->SetCurrentCapped(m_pfHumanStatsBackup[6], false);
        GetSkillStatistic(SKILL_ACROBATICS)->SetCurrentCapped(m_pfHumanStatsBackup[7], false);
        m_akAttributes[ATTRIBUTE_INTELLIGENCE].SetCurrentCapped(m_pfHumanStatsBackup[11], false);
        UI_UpdatePlayerAttribute(m_pfHumanStatsBackup[11], ATTRIBUTE_INTELLIGENCE);
        m_akAttributes[ATTRIBUTE_WILLPOWER].SetCurrentCapped(m_pfHumanStatsBackup[12], false);
        UI_UpdatePlayerAttribute(m_pfHumanStatsBackup[12], ATTRIBUTE_WILLPOWER);
        m_akAttributes[ATTRIBUTE_PERSONALITY].SetCurrentCapped(m_pfHumanStatsBackup[13], false);
        UI_UpdatePlayerAttribute(m_pfHumanStatsBackup[13], ATTRIBUTE_PERSONALITY);
        m_akAttributes[ATTRIBUTE_LUCK].SetCurrentCapped(m_pfHumanStatsBackup[14], false);
        UI_UpdatePlayerAttribute(m_pfHumanStatsBackup[14], ATTRIBUTE_LUCK);
        GetSkillStatistic(SKILL_BLOCK)->SetCurrentCapped(m_pfHumanStatsBackup[15], false);
        GetSkillStatistic(SKILL_ARMORER)->SetCurrentCapped(m_pfHumanStatsBackup[16], false);
        GetSkillStatistic(SKILL_MEDIUM_ARMOR)->SetCurrentCapped(m_pfHumanStatsBackup[17], false);
        GetSkillStatistic(SKILL_HEAVY_ARMOR)->SetCurrentCapped(m_pfHumanStatsBackup[18], false);
        GetSkillStatistic(SKILL_BLUNT_WEAPON)->SetCurrentCapped(m_pfHumanStatsBackup[19], false);
        GetSkillStatistic(SKILL_LONG_BLADE)->SetCurrentCapped(m_pfHumanStatsBackup[20], false);
        GetSkillStatistic(SKILL_AXE)->SetCurrentCapped(m_pfHumanStatsBackup[21], false);
        GetSkillStatistic(SKILL_SPEAR)->SetCurrentCapped(m_pfHumanStatsBackup[22], false);
        GetSkillStatistic(SKILL_DESTRUCTION)->SetCurrentCapped(m_pfHumanStatsBackup[23], false);
        GetSkillStatistic(SKILL_ALTERATION)->SetCurrentCapped(m_pfHumanStatsBackup[24], false);
        GetSkillStatistic(SKILL_ILLUSION)->SetCurrentCapped(m_pfHumanStatsBackup[25], false);
        GetSkillStatistic(SKILL_CONJURATION)->SetCurrentCapped(m_pfHumanStatsBackup[26], false);
        GetSkillStatistic(SKILL_MYSTICISM)->SetCurrentCapped(m_pfHumanStatsBackup[27], false);
        GetSkillStatistic(SKILL_RESTORATION)->SetCurrentCapped(m_pfHumanStatsBackup[28], false);
        GetSkillStatistic(SKILL_ENCHANT)->SetCurrentCapped(m_pfHumanStatsBackup[29], false);
        GetSkillStatistic(SKILL_ALCHEMY)->SetCurrentCapped(m_pfHumanStatsBackup[30], false);
        GetSkillStatistic(SKILL_SECURITY)->SetCurrentCapped(m_pfHumanStatsBackup[31], false);
        GetSkillStatistic(SKILL_SNEAK)->SetCurrentCapped(m_pfHumanStatsBackup[32], false);
        GetSkillStatistic(SKILL_LIGHT_ARMOR)->SetCurrentCapped(m_pfHumanStatsBackup[33], false);
        GetSkillStatistic(SKILL_SHORT_BLADE)->SetCurrentCapped(m_pfHumanStatsBackup[34], false);
        GetSkillStatistic(SKILL_MARKSMAN)->SetCurrentCapped(m_pfHumanStatsBackup[35], false);
        GetSkillStatistic(SKILL_MERCANTILE)->SetCurrentCapped(m_pfHumanStatsBackup[36], false);
        GetSkillStatistic(SKILL_SPEECHCRAFT)->SetCurrentCapped(m_pfHumanStatsBackup[37], false);

        g_pWorldController->GetMobilePlayer()->CalcDerivedStats(0);
        // Keep the fraction of health remaining across the change of base health.
        float fHealthFraction = m_kHealth.GetCurrent() / m_kHealth.GetBase();
        m_kHealth.SetBase(m_pfHumanStatsBackup[8]);
        float fHealth = m_kHealth.GetBase() * fHealthFraction;
        m_kHealth.SetCurrentCapped(fHealth, false);
        UpdateHealthBar(m_kHealth.GetCurrent(), m_pfHumanStatsBackup[8]);
        m_kFatigue.SetCurrentCapped(m_kFatigue.GetBase(), false);
        UpdateFatigueBar(m_kFatigue.GetCurrent(), m_kFatigue.GetBase());
        m_kMagicka.SetCurrentCapped(m_kMagicka.GetBase(), false);
        UpdateMagickaBar(m_kMagicka.GetCurrent(), m_kMagicka.GetBase());
        delete[] m_pfHumanStatsBackup;
        m_pfHumanStatsBackup = 0;
        UI_UpdateStatsPane();
    }

    MobileNPC::ChangeWerewolf(bWerewolf);
    if (m_pFirstPersonReference->m_spSceneNode) {
        NiNode* pParent = NODE_TRANSFORM(m_pFirstPersonReference->m_spSceneNode)->m_pParent;
        m_pFirstPersonReference->ResetVisualNode(0);
        NiNode* pNode = m_pFirstPersonReference->GetSceneGraphNode();
        pParent->AttachChild(pNode, true);
        pNode->UpdateEffects();
        pNode->UpdateProperties();
        pParent->Update(0.0f, false, true);
    }
    (Is3rdPerson() ? m_pFirstPersonReference : m_pReference)->GetSceneGraphNode()->SetAppCulled(true);
    m_pAIPlanner->AssignMobileActor(this);
    g_pWorldController->m_pMobManager->AddPlayerAsCollider();
    SetupCameras();

    CrimeEvent kCrime;
    kCrime.m_pCriminal = this;
    kCrime.m_fTimestamp = (float)timeGetTime();
    kCrime.m_iType = CRIME_TYPE_WEREWOLF;
    *(NiPoint3*)kCrime.m_afPosition = *GetReferencePosition();
    kCrime.m_strBountyKey = "werewolf";
    kCrime.m_pVictim = this;
    if (GetProcessManager(g_pWorldController->m_pMobManager)->DetectPresence(kCrime.m_pCriminal, true)) {
        GetProcessManager(g_pWorldController->m_pMobManager)->CheckAlarmRadius(kCrime.m_pVictim, kCrime.m_pWitnesses);
    }
    if (kCrime.m_pWitnesses->m_uiCount) AsStdList(m_kCommittedCrimes).push_back(kCrime);

    UI_SetHudMagicText(g_acEmptyText, (const char*)g_pWorldController->GetGameSettingValue(GMST_sNone), 0);
    UI_UpdateCurrentMagicFillBar(0, 1, -1.0f, -1.0f, -1.0f);
    UI_SetCurrentMagicIcon(0);
    UI_SetMultiFillBar(1, 1, 1.0f, 0.5f, 0.5f);
    Element* pMenu = UI_FindMenu(g_idMenuInventory);
    if (pMenu) pMenu->SetVisible(false);
    pMenu = UI_FindMenu(g_idMenuMagic);
    if (pMenu) pMenu->SetVisible(false);
}
