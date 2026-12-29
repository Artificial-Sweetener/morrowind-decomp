// DialogueInfo: reading a response's INFO record.
#include <stdlib.h>
#include <string.h>
#include <game/actor.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/dialogue.h>
#include <game/script.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/util.h>

// An older form of the DATA subrecord.
struct DialogueInfoData20 {
    int m_iType;
    int m_iDispositionOrJournalIndex;
    int m_iNPCRank;
    int m_iNPCSex;
    int m_iPCRank;
};

// What an SCVR condition compares.
enum {
    CONDITIONAL_NONE = 0,
    CONDITIONAL_FUNCTION = 1,
    CONDITIONAL_GLOBAL = 2,
    CONDITIONAL_LOCAL = 3,
    CONDITIONAL_JOURNAL = 4,
    CONDITIONAL_ITEM = 5,
    CONDITIONAL_DEAD = 6,
    CONDITIONAL_NOT_ACTOR = 7,
    CONDITIONAL_NOT_FACTION = 8,
    CONDITIONAL_NOT_CLASS = 9,
    CONDITIONAL_NOT_RACE = 10,
    CONDITIONAL_NOT_CELL = 11,
    CONDITIONAL_NOT_LOCAL = 12
};

// Whether a result script holds nothing but white space and comments.
static inline bool IsBlankScript(const char* pcText, int iLength) {
    if (!pcText || !iLength) return true;
    bool bFound = false;
    bool bComment = false;
    int i = 0;
    if (i < iLength) {
        do {
            switch (pcText[i]) {
            case ';':
                bComment = true;
                break;
            case '\n':
            case '\r':
                bComment = false;
                break;
            case ' ':
            case '\t':
                break;
            default:
                if (!bComment) {
                    bFound = true;
                    goto done;
                }
            }
        } while (++i < iLength);
    }
done:
    return !bFound;
}

// Conditions of the older ENAM, GNAM and JNAM forms fill the last three slots,
// with iConditional set to -2, -3 and -1 for the value that follows.
bool DialogueInfo::LoadObjectSpecific(TES3File* pFile) {
    int iSize;
    int iConditional = 0;
    int iTag = pFile->GetFirstSubrecord();
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    if (iTag != 'OFNI') return false;
    if (!pFile->GetFlag20()) m_lFileOffset = pFile->m_uiFileOffsetNextForm;
    for (iTag = pFile->GetNextSubrecord(); iTag; iTag = pFile->GetNextSubrecord()) {
        switch (iTag) {
        case 'ELED':
            SetDeleted(true);
            break;
        case 'ATAD':
            switch (pFile->GetChunkSize()) {
            default:
                ReportWarning("Unrecognized TOPIC_INFO_DATA data struct in file '%s'!\r\n", pFile->m_szFileName);
                break;
            case sizeof(DialogueInfoData20): {
                DialogueInfoData20 kData;
                pFile->ReadChunkData(&kData, sizeof(kData));
                m_iDispositionOrJournalIndex = kData.m_iDispositionOrJournalIndex;
                m_cPCRank = kData.m_iPCRank;
                m_cNPCRank = kData.m_iNPCRank;
                m_cNPCSex = kData.m_iNPCSex;
                m_ucType = kData.m_iType;
                break;
            }
            case 12:
                pFile->ReadChunkData(&m_ucType, 12);
                break;
            }
            if ((signed char)m_ucType >= 5) SetDeleted(true);
            break;
        case 'FTSQ':   // reaching the entry finishes the quest
            SetFlag100(true);
            break;
        case 'MANB': {
            iSize = pFile->GetChunkSize();
            char* pcScript = new char[iSize + 1];
            pcScript[iSize] = 0;
            pFile->ReadChunkData(pcScript, 0);
            // This object flag marks a response that has a result script.
            if (IsBlankScript(pcScript, iSize)) {
                SetEmptyInventory(false);
            } else {
                SetEmptyInventory(true);
            }
            delete pcScript;
            break;
        }
        case 'MANA':
            pFile->ReadChunkData(pcBuffer, 64);
            g_pDialogueLoadCell = g_pDataHandler->m_pNonDynamicData->GetCellByName(pcBuffer);
            if (!g_pDialogueLoadCell) {
                ReportWarning("Cell \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer,
                              g_apcDialogueTypeNames[(signed char)m_ucType]);
            }
            break;
        case 'MANC':
            pFile->ReadChunkData(pcBuffer, 32);
            g_pDialogueLoadClass = g_pDataHandler->m_pNonDynamicData->FindClass(pcBuffer);
            if (!g_pDialogueLoadClass) {
                ReportWarning("Class \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer,
                              g_apcDialogueTypeNames[(signed char)m_ucType]);
            }
            break;
        case 'MANI':
            pFile->ReadChunkData(m_pLoadLinkNode->m_pcName, 32);
            break;
        case 'MANF':
            pFile->ReadChunkData(pcBuffer, 32);
            if (!_stricmp(pcBuffer, "FFFF")) {
                g_pDialogueLoadNPCFaction = (Faction*)-1;
            } else {
                g_pDialogueLoadNPCFaction = g_pDataHandler->m_pNonDynamicData->FindFaction(pcBuffer);
                if (!g_pDialogueLoadNPCFaction) {
                    ReportWarning("Faction \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer,
                                  g_apcDialogueTypeNames[(signed char)m_ucType]);
                }
            }
            break;
        case 'MAND':
            pFile->ReadChunkData(pcBuffer, 32);
            g_pDialogueLoadPCFaction = g_pDataHandler->m_pNonDynamicData->FindFaction(pcBuffer);
            if (!g_pDialogueLoadPCFaction) {
                ReportWarning("Faction \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer,
                              g_apcDialogueTypeNames[(signed char)m_ucType]);
            }
            break;
        case 'MANE':
            iConditional = -2;
            pFile->ReadChunkData(pcBuffer, 32);
            pcBuffer[pFile->GetChunkSize()] = 0;
            g_akDialogueLoadConditionals[4].m_ucType = CONDITIONAL_ITEM;
            g_akDialogueLoadConditionals[4].m_ucCompareOperator = pcBuffer[0] - '0';
            g_akDialogueLoadConditionals[4].m_pValue = g_pDataHandler->m_pNonDynamicData->ResolveObject(pcBuffer + 1);
            if (!g_akDialogueLoadConditionals[4].m_pValue) {
                ReportWarning("Object \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer + 1,
                              g_apcDialogueTypeNames[(signed char)m_ucType]);
                g_akDialogueLoadConditionals[4].m_ucType = CONDITIONAL_NONE;
            }
            break;
        case 'MANG':
            iConditional = -3;
            pFile->ReadChunkData(pcBuffer, 32);
            pcBuffer[pFile->GetChunkSize()] = 0;
            g_akDialogueLoadConditionals[5].m_ucType = CONDITIONAL_DEAD;
            g_akDialogueLoadConditionals[5].m_ucCompareOperator = pcBuffer[0] - '0';
            g_akDialogueLoadConditionals[5].m_pValue = g_pDataHandler->m_pNonDynamicData->ResolveObject(pcBuffer + 1);
            if (!g_akDialogueLoadConditionals[5].m_pValue) {
                ReportWarning("Object \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer + 1,
                              g_apcDialogueTypeNames[(signed char)m_ucType]);
                g_akDialogueLoadConditionals[5].m_ucType = CONDITIONAL_NONE;
            }
            break;
        case 'MANJ': {
            iConditional = -1;
            pFile->ReadChunkData(pcBuffer, 32);
            pcBuffer[pFile->GetChunkSize()] = 0;
            g_akDialogueLoadConditionals[3].m_ucType = CONDITIONAL_JOURNAL;
            g_akDialogueLoadConditionals[3].m_ucCompareOperator = pcBuffer[0] - '0';
            NonDynamicData* pData = g_pDataHandler->m_pNonDynamicData;
            g_akDialogueLoadConditionals[3].m_pValue = pData->FindDialogue(pcBuffer + 1);
            if (!g_akDialogueLoadConditionals[3].m_pValue) {
                g_akDialogueLoadConditionals[3].m_ucType = CONDITIONAL_NONE;
            }
            break;
        }
        case 'MANP':
            pFile->ReadChunkData(m_pLoadLinkNode->m_pcPrevious, 32);
            break;
        case 'MANN':
            pFile->ReadChunkData(m_pLoadLinkNode->m_pcNext, 32);
            break;
        case 'MANO':
            pFile->ReadChunkData(pcBuffer, 32);
            g_pDialogueLoadActor = (Actor*)g_pDataHandler->m_pNonDynamicData->ResolveObject(pcBuffer);
            if (!g_pDialogueLoadActor) {
                ReportWarning("Object \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer,
                              g_apcDialogueTypeNames[(signed char)m_ucType]);
            }
            break;
        case 'MANR':
            pFile->ReadChunkData(pcBuffer, 32);
            g_pDialogueLoadRace = g_pDataHandler->m_pNonDynamicData->FindRace(pcBuffer);
            if (!g_pDialogueLoadRace) {
                ReportWarning("Race \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer,
                              g_apcDialogueTypeNames[(signed char)m_ucType]);
            }
            break;
        case 'MANS': {
            char acPath[32];
            pFile->ReadChunkData(acPath, 32);
            TES3_SetStringSlot(&g_pcDialogueLoadSoundPath, acPath);
            break;
        }
        case 'NTSQ':   // the text is the quest's name
            SetFlag40(true);
            break;
        case 'RVCS': {
            pFile->ReadChunkData(pcBuffer, 512);
            pcBuffer[pFile->GetChunkSize()] = 0;
            iConditional = pcBuffer[0] - '0';
            char cType = pcBuffer[1];
            if (cType < 'A') {
                g_akDialogueLoadConditionals[iConditional].m_ucType = cType - '0';
            } else {
                g_akDialogueLoadConditionals[iConditional].m_ucType = cType - 'A' + 10;
            }
            g_akDialogueLoadConditionals[iConditional].m_cConstantType = pcBuffer[2];
            g_akDialogueLoadConditionals[iConditional].m_ucCompareOperator = pcBuffer[4] - '0';
            switch ((signed char)g_akDialogueLoadConditionals[iConditional].m_ucType) {
            case CONDITIONAL_LOCAL:
            case CONDITIONAL_NOT_LOCAL: {
                iSize = strlen(pcBuffer + 5) + 1;
                g_akDialogueLoadConditionals[iConditional].m_pValue = calloc(1, iSize);
                strcpy((char*)g_akDialogueLoadConditionals[iConditional].m_pValue, pcBuffer + 5);
                bool bFound = false;
                for (IteratedList::Node* pNode = g_pDataHandler->m_pNonDynamicData->m_pScripts->GetFirst(); pNode; pNode = pNode->m_pNext) {
                    Script* pScript = (Script*)pNode->m_pData;
                    int iIndex;
                    if (pScript && pScript->GetLocalVarIndexAndType(pcBuffer + 5, &iIndex)) {
                        bFound = true;
                        break;
                    }
                }
                if (!bFound) {
                    ReportWarning("Script variable \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer + 5,
                                  g_apcDialogueTypeNames[(signed char)m_ucType]);
                    g_akDialogueLoadConditionals[iConditional].m_ucType = CONDITIONAL_NONE;
                }
                break;
            }
            case CONDITIONAL_GLOBAL:
                g_akDialogueLoadConditionals[iConditional].m_pValue = g_pDataHandler->m_pNonDynamicData->FindGlobalVariable(pcBuffer + 5);
                if (!g_akDialogueLoadConditionals[iConditional].m_pValue) {
                    ReportWarning("Global variable \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer + 5,
                                  g_apcDialogueTypeNames[(signed char)m_ucType]);
                    g_akDialogueLoadConditionals[iConditional].m_ucType = CONDITIONAL_NONE;
                }
                break;
            case CONDITIONAL_FUNCTION: {
                int iFunction = (pcBuffer[2] - '0') * 10 + (pcBuffer[3] - '0');
                g_akDialogueLoadConditionals[iConditional].m_pValue = (void*)iFunction;
                if (iFunction < 0 || iFunction >= 74) g_akDialogueLoadConditionals[iConditional].m_pValue = 0;
                g_akDialogueLoadConditionals[iConditional].m_cConstantType = 0;
                break;
            }
            case CONDITIONAL_JOURNAL: {
                NonDynamicData* pData = g_pDataHandler->m_pNonDynamicData;
                g_akDialogueLoadConditionals[iConditional].m_pValue = pData->FindDialogue(pcBuffer + 5);
                if (!g_akDialogueLoadConditionals[iConditional].m_pValue) {
                    g_akDialogueLoadConditionals[iConditional].m_ucType = CONDITIONAL_NONE;
                }
                break;
            }
            case CONDITIONAL_ITEM:
            case CONDITIONAL_DEAD:
            case CONDITIONAL_NOT_ACTOR:
                g_akDialogueLoadConditionals[iConditional].m_pValue = g_pDataHandler->m_pNonDynamicData->ResolveObject(pcBuffer + 5);
                if (!g_akDialogueLoadConditionals[iConditional].m_pValue) {
                    ReportWarning("Object \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer + 5,
                                  g_apcDialogueTypeNames[(signed char)m_ucType]);
                    g_akDialogueLoadConditionals[iConditional].m_ucType = CONDITIONAL_NONE;
                }
                break;
            case CONDITIONAL_NOT_FACTION:
                g_akDialogueLoadConditionals[iConditional].m_pValue = g_pDataHandler->m_pNonDynamicData->FindFaction(pcBuffer + 5);
                if (!g_akDialogueLoadConditionals[iConditional].m_pValue) {
                    ReportWarning("Faction \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer + 5,
                                  g_apcDialogueTypeNames[(signed char)m_ucType]);
                    g_akDialogueLoadConditionals[iConditional].m_ucType = CONDITIONAL_NONE;
                }
                break;
            case CONDITIONAL_NOT_CLASS:
                g_akDialogueLoadConditionals[iConditional].m_pValue = g_pDataHandler->m_pNonDynamicData->FindClass(pcBuffer + 5);
                if (!g_akDialogueLoadConditionals[iConditional].m_pValue) {
                    ReportWarning("Class \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer + 5,
                                  g_apcDialogueTypeNames[(signed char)m_ucType]);
                    g_akDialogueLoadConditionals[iConditional].m_ucType = CONDITIONAL_NONE;
                }
                break;
            case CONDITIONAL_NOT_RACE:
                g_akDialogueLoadConditionals[iConditional].m_pValue = g_pDataHandler->m_pNonDynamicData->FindRace(pcBuffer + 5);
                if (!g_akDialogueLoadConditionals[iConditional].m_pValue) {
                    ReportWarning("Race \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer + 5,
                                  g_apcDialogueTypeNames[(signed char)m_ucType]);
                    g_akDialogueLoadConditionals[iConditional].m_ucType = CONDITIONAL_NONE;
                }
                break;
            case CONDITIONAL_NOT_CELL:
                g_akDialogueLoadConditionals[iConditional].m_pValue = g_pDataHandler->m_pNonDynamicData->GetCellByName(pcBuffer + 5);
                if (!g_akDialogueLoadConditionals[iConditional].m_pValue) {
                    ReportWarning("Cell \"%s\" not found for dialogue type %s\r\nInfo \"EMPTY\"\r\n", pcBuffer + 5,
                                  g_apcDialogueTypeNames[(signed char)m_ucType]);
                    g_akDialogueLoadConditionals[iConditional].m_ucType = CONDITIONAL_NONE;
                }
                break;
            }
            break;
        }
        case 'RTSQ':   // reaching the entry restarts the quest
            SetFlag200(true);
            break;
        case 'TDCA':
            pFile->ReadChunkData(pcBuffer, 0);
            m_pFirstHeardFrom = (Actor*)g_pDataHandler->m_pNonDynamicData->ResolveObject(pcBuffer);
            if (m_pFirstHeardFrom && m_pFirstHeardFrom->IsActorInstance()) {
                m_pFirstHeardFrom = m_pFirstHeardFrom->GetBaseActor();
            }
            if (!m_pFirstHeardFrom) ReportWarning("Unable to locate speaker '%s' in Info load.\r\n", pcBuffer);
            break;
        case 'VTNI': {
            pFile->ReadChunkData(&iSize, 0);
            switch (iConditional) {
            case -1:
                g_akDialogueLoadConditionals[3].m_fCompareValue = iSize;
                break;
            case -2:
                g_akDialogueLoadConditionals[4].m_fCompareValue = iSize;
                break;
            case -3:
                g_akDialogueLoadConditionals[5].m_fCompareValue = iSize;
                break;
            default:
                g_akDialogueLoadConditionals[iConditional].m_fCompareValue = iSize;
            }
            break;
        }
        case 'VTLF':
            pFile->ReadChunkData(&g_akDialogueLoadConditionals[iConditional].m_fCompareValue, 0);
            break;
        }
        if (!pFile->HasNextSubrecord()) break;
    }
    if (!g_pDataHandler->m_pNonDynamicData->m_bIsSavingOrLoading) MemberVarsToConditionInfo();
    return true;
}
