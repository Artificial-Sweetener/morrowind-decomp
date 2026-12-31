// TES3::Book: records, skill training and reading.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <game/book.h>
#include <game/util.h>
#include <windows.h>
#include <game/script.h>
#include <game/tes3_file.h>
#include <game/magic.h>
#include <game/string_buffer.h>
#include <game/record_script.h>
#include <game/record_links.h>
#include <game/data_handler.h>
#include <game/object_type.h>
#include <game/audio_controller.h>
#include <game/class.h>
#include <game/mobile.h>
#include <game/ui.h>
#include <game/world_controller.h>

void UI_ShowBookMenu(const char* pcText);                 // 0x005ac2a0
void UI_ShowScrollMenu(const char* pcText);               // 0x006138a0
void UI_ShowSkillIncrease(int iSkill, char* pcMessage);   // 0x00629fc0

static const int GMST_sBookSkillMessage = 0x252;

Book::Book() {
    m_pcModel = 0;
    m_pcName = 0;
    m_pScript = 0;
    m_pcIcon = 0;
    TES3_SetStringSlot(&m_pcModel, 0);
    TES3_SetStringSlot(&m_pcName, 0);
    m_pScript = 0;
    TES3_SetStringSlot(&m_pcIcon, 0);
    memset(&m_fWeight, 0, 20);   // weight, value, type, skill, capacity
    delete g_pcBookTextCache;
    g_pcBookTextCache = 0;
    m_kObjectType.m_iType = OBJECT_TYPE_BOOK;
    m_pEnchantment = 0;
    SetSharedStrings(true);
}

Book::~Book() {
    delete g_pcBookTextCache;
    g_pcBookTextCache = 0;
    if (!GetSharedStrings() && m_pEnchantment) free(m_pEnchantment);
    TES3_SetStringSlot(&m_pcModel, 0);
    TES3_SetStringSlot(&m_pcName, 0);
    TES3_SetStringSlot(&m_pcIcon, 0);
    if (!GetSharedStrings() && m_pScript) free(m_pScript);
}

bool Book::SaveRecordSpecific(TES3File* pFile) {
    WriteFileHeader(pFile);
    pFile->WriteChunkData('EMAN', PhysicalObject::GetObjectID(), lstrlenA(PhysicalObject::GetObjectID()) + 1);
    pFile->WriteChunkData('LDOM', GetModelPath(), lstrlenA(GetModelPath()) + 1);
    if (strlen(GetName())) pFile->WriteChunkData('MANF', GetName(), lstrlenA(GetName()) + 1);
    pFile->WriteChunkData('TDKB', &m_fWeight, 20);
    if (m_pScript) pFile->WriteChunkData('IRCS', m_pScript->GetObjectID(), lstrlenA(m_pScript->GetObjectID()) + 1);
    if (GetIconPath()[0] && _stricmp("Inventory Image", GetIconPath())) pFile->WriteChunkData('XETI', GetIconPath(), lstrlenA(GetIconPath()) + 1);
    if (m_pEnchantment) pFile->WriteChunkData('MANE', m_pEnchantment->GetObjectID(), strlen(m_pEnchantment->GetObjectID()) + 1);
    pFile->EndRecord();
    return true;
}

// Without file flag 0x20 the record's offset is kept for reading the text.
bool Book::LoadObjectSpecific(TES3File* pFile) {
    int iRecordTag = pFile->GetFirstSubrecord();
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    if (iRecordTag != 'KOOB') return false;
    if (!pFile->GetFlag20()) m_uiTextFileOffset = pFile->m_uiFileOffsetNextForm;
    char szID[32];
    m_uiObjectFlags = pFile->m_kCurrentFormHeader.m_uiFlags;
    SetSharedStrings(false);
    int iTag = pFile->GetNextSubrecord();
    while (iTag) {
        switch (iTag) {
        case 'EMAN':
            pFile->ReadChunkData(szID, sizeof(szID));
            PhysicalObject::SetID(szID);
            break;
        case 'ELED':
            SetDeleted(true);
            break;
        case 'IRCS': {
            unsigned int uiSize = pFile->m_kCurrentChunkHeader.m_uiSize;
            if (uiSize) {
                if (m_pScript) {
                    free(m_pScript);
                    m_pScript = 0;
                }
                char* pcText = (char*)malloc(uiSize + 1);
                pFile->ReadChunkData(pcText, uiSize);
                pcText[uiSize] = 0;
                m_pScript = (Script*)pcText;
            }
            break;
        }
        case 'LDOM':
            pFile->ReadChunkData(szID, sizeof(szID));
            SetModelPath(szID);
            break;
        case 'MANE':
            if (m_pEnchantment) free(m_pEnchantment);
            pFile->ReadChunkData(pcBuffer, 0);
            m_pEnchantment = (Enchantment*)malloc(strlen(pcBuffer) + 1);
            strcpy((char*)m_pEnchantment, pcBuffer);
            break;
        case 'XETI':
            pFile->ReadChunkData(szID, sizeof(szID));
            TES3_SetStringSlot(&m_pcIcon, szID);
            break;
        case 'TDKB':
            pFile->ReadChunkData(&m_fWeight, 20);
            break;
        case 'MANF':
            pFile->ReadChunkData(szID, sizeof(szID));
            SetName(szID);
            break;
        }
        if (!pFile->HasNextSubrecord()) break;
        iTag = pFile->GetNextSubrecord();
    }
    return true;
}

// Books that are not scrolls lose their enchantment.
void Book::ResolveInternalIDs(NonDynamicData* pData) {
    if (m_pEnchantment) ResolveEnchantmentSlot(m_pEnchantment, pData, "Unable to locate Enchanting '%s'.");
    if (!m_iBookType && m_pEnchantment) {
        ReportWarning("Only scrolls can be enchanted now.\nEnchanting cleared on book '%s'. ", PhysicalObject::GetObjectID());
        m_pEnchantment = 0;
    }
    CheckEnchantmentSlot(m_pEnchantment, this);
    ResolveScriptSlot((char*&)m_pScript, this);
    SetSharedStrings(true);
}

struct BookBlock {
    int m_ai[5];
};

void Book::Copy(BaseObject* pFrom, int iUnused) {
    if (pFrom->m_kObjectType.Get() == 'KOOB') {
        Book* p = (Book*)pFrom;
        PhysicalObject::SetID(pFrom->GetObjectID());
        SetName(pFrom->GetName());
        SetModelPath(pFrom->GetModelPath());
        TES3_SetStringSlot(&m_pcIcon, pFrom->GetIconPath());
        if (!g_pDataHandler->m_pNonDynamicData->m_bIsSavingOrLoading) {
            SetSourceMod(pFrom->GetSourceMod());
            SetFlag01(pFrom->GetSourceMod()->GetFlag01());
            m_uiTextFileOffset = p->m_uiTextFileOffset;
        }
        *(BookBlock*)&m_fWeight = *(BookBlock*)&p->m_fWeight;
        CopyScriptSlot((char*&)m_pScript, this, pFrom);
        CopyEnchantmentSlot(m_pEnchantment, this, pFrom);
        SetSharedStrings(pFrom->GetSharedStrings());
    }
}

void Book::TeachSkill(MobilePlayer* pPlayer) {   // 0x004a2700
    if (m_iSkillToRaise != -1) {
        pPlayer->GetSkillStatistic(m_iSkillToRaise)->ModBaseAndCurrentCapped(1.0f, true, true);
        int* piClassSkills = g_pWorldController->GetMobilePlayer()->GetNPCInstance()->GetClass()->m_aiSkills;
        Skill* pSkill = g_pDataHandler->GetNonDynamicData()->GetSkill(m_iSkillToRaise);
        int iAttribute = pSkill->m_iGoverningAttribute;
        if (pPlayer == g_pWorldController->GetMobilePlayer()) {
            for (int i = 0; i < 5; i++, piClassSkills += 2) {
                if (pSkill->m_iSkill == piClassSkills[0]) {
                    int iIncrease = g_pWorldController->GetGameSettingValue(GMST_iLevelupMajorMult);
                    MobilePlayer* pMainPlayer = g_pWorldController->GetMobilePlayer();
                    pMainPlayer->m_iLevelUpProgress += iIncrease;
                    g_pWorldController->GetMobilePlayer()->m_aiLevelupPerAttributeCount[iAttribute] +=
                        g_pWorldController->GetGameSettingValue(GMST_iLevelupMajorMult);
                    goto notify;
                }
                if (pSkill->m_iSkill == piClassSkills[1]) {
                    int iIncrease = g_pWorldController->GetGameSettingValue(GMST_iLevelupMinorMult);
                    MobilePlayer* pMainPlayer = g_pWorldController->GetMobilePlayer();
                    pMainPlayer->m_iLevelUpProgress += iIncrease;
                    g_pWorldController->GetMobilePlayer()->m_aiLevelupPerAttributeCount[iAttribute] +=
                        g_pWorldController->GetGameSettingValue(GMST_iLevelupMinorMult);
                    goto notify;
                }
            }
            g_pWorldController->GetMobilePlayer()->m_aiLevelupPerAttributeCount[iAttribute] +=
                g_pWorldController->GetGameSettingValue(GMST_iLevelupMiscMultAttriubte);
        notify:
            char* pcMessage = g_kThreadSafeStringBuffer.Get();
            char* pcSkill = g_kThreadSafeStringBuffer.GetSecondary();
            float fSkill = g_pWorldController->GetMobilePlayer()->GetSkillValue(m_iSkillToRaise);
            sprintf(pcMessage, (const char*)g_pWorldController->GetGameSettingValue(GMST_sBookSkillMessage));
            sprintf(pcSkill, (const char*)g_pWorldController->GetGameSettingValue(GMST_sNotifyMessage39),
                (const char*)g_pWorldController->GetGameSettingValue(GMST_sSkillBlock + m_iSkillToRaise), (int)fSkill);
            strcat(pcMessage, pcSkill);
            AudioController* pAudio = g_pWorldController->m_pAudioController;
            // The aggregate keeps the receiver load in the scaled-volume calculation.
            struct BookSkillSound {
                int m_iVolume;
                DataHandler* m_pData;
            };
            BookSkillSound kSound = { pAudio->m_ucVolumeEffects * pAudio->m_ucVolumeMaster / 250, g_pDataHandler };
            kSound.m_pData->AddTemporarySound("Fx\\inter\\levelUp.wav", 0, 0, kSound.m_iVolume, 1.0f, false, 0);
            UI_ShowSkillIncrease(pSkill->m_iSkill, pcMessage);
            UI_UpdateStatsPane();
        }
        m_iSkillToRaise = -1;
        SetObjectModified(true);
        int iProgress = g_pWorldController->GetMobilePlayer()->m_iLevelUpProgress;
        if (iProgress >= g_pWorldController->GetGameSettingValue(GMST_iLevelupTotal)) {
            UI_ShowMessageBox((const char*)g_pWorldController->GetGameSettingValue(GMST_sLevelUpMsg), 0, true);
        }
    }
    if (m_iBookType) {
        if (GetEnchantment() && !m_uiTextFileOffset) UI_ShowScrollMenu(GetEnchantment()->DescribeEffects());
        else UI_ShowScrollMenu(LoadBookText());
    } else {
        UI_ShowBookMenu(LoadBookText());
    }
}

char* Book::LoadBookText() {
    delete g_pcBookTextCache;
    g_pcBookTextCache = 0;
    if (m_uiTextFileOffset && GetSourceMod()) {
        TES3File* pSource = GetSourceMod();
        TES3File kFile(pSource->m_szPath, pSource->m_szFileName, 0);
        kFile.CollectActiveMods2(g_pDataHandler->GetNonDynamicData()->GetGameFiles(), false);
        if (!kFile.Reopen(0, false)) return 0;
        if (!kFile.SetFilePointer(m_uiTextFileOffset)) {
            kFile.Close();
            return 0;
        }
        if (kFile.GetFirstSubrecord() != 'KOOB') {
            kFile.Close();
            return 0;
        }
        do {
            if (kFile.GetNextSubrecord() == 'TXET') {
                unsigned int uiSize = kFile.m_kCurrentChunkHeader.m_uiSize;
                g_pcBookTextCache = new char[uiSize + 1];
                g_pcBookTextCache[uiSize] = 0;
                kFile.ReadChunkData(g_pcBookTextCache, 0);
            }
        } while (kFile.HasNextSubrecord());
        kFile.Close();
    }
    return g_pcBookTextCache;
}
