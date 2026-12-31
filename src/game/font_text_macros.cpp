// Substitutes built-in text macros and global variables for display.
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <game/cell.h>
#include <game/class.h>
#include <game/data_handler.h>
#include <game/faction.h>
#include <game/font.h>
#include <game/global_variable.h>
#include <game/input_controller.h>
#include <game/mobile.h>
#include <game/npc.h>
#include <game/race.h>
#include <game/string_buffer.h>
#include <game/world_controller.h>

enum FontTextMacro {
    MACRO_NAME,
    MACRO_RACE,
    MACRO_CLASS,
    MACRO_FACTION,
    MACRO_RANK,
    MACRO_CELL,
    MACRO_PLAYER_NAME,
    MACRO_PLAYER_RACE,
    MACRO_PLAYER_CLASS,
    MACRO_PLAYER_RANK,
    MACRO_PLAYER_NEXT_RANK,
    MACRO_PLAYER_BOUNTY,
    MACRO_ACTION_FIRST,
    MACRO_COUNT = MACRO_ACTION_FIRST + ACTION_REST + 1
};

extern const char* g_apcFontTextMacros[MACRO_COUNT];   // 0x00775b3c: working name

static const unsigned int SUBSTITUTION_BUFFER_STEP = 1024;

static inline void GrowSubstitutionBuffer() {
    g_uiSubstitutedTextSize += SUBSTITUTION_BUFFER_STEP;
    g_pcSubstitutedText = (char*)realloc(g_pcSubstitutedText, g_uiSubstitutedTextSize);
}

void Font::SubstituteTextMacros(Actor* pActor, char* pcText) {   // 0x0040be50
    int iTextSize = strlen(pcText) + 1;
    NPC* pPlayer = ((NPCInstance*)g_pWorldController->GetMobilePlayer()->GetNPCInstance())->m_pNPC;
    char* pcBuffer = g_kThreadSafeStringBuffer.Get();
    free(g_pcSubstitutedText);
    g_uiSubstitutedTextSize = SUBSTITUTION_BUFFER_STEP;
    g_pcSubstitutedText = (char*)malloc(g_uiSubstitutedTextSize);

    int i = 0;
    int iWritten = 0;
    for (; i < iTextSize; i++) {
        if (pcText[i] == '%' || pcText[i] == '^') {
            int iMacro = 0;
            for (; iMacro < MACRO_COUNT; iMacro++) {
                if (_strnicmp(pcText + i + 1, g_apcFontTextMacros[iMacro], strlen(g_apcFontTextMacros[iMacro])) == 0) {
                    break;
                }
            }

            if (iMacro < MACRO_COUNT) {
                Race* pRace = pActor->GetRace();
                Class* pClass = pActor->GetClass();
                Faction* pFaction = pActor->GetFaction();
                i += strlen(g_apcFontTextMacros[iMacro]);
                const char* pcReplacement = 0;
                switch (iMacro) {
                case MACRO_NAME:
                    pcReplacement = pActor->GetName();
                    break;
                case MACRO_RACE:
                    if (pRace) pcReplacement = pRace->GetObjectID();
                    break;
                case MACRO_CLASS:
                    if (pClass) pcReplacement = pClass->GetObjectID();
                    break;
                case MACRO_FACTION:
                    if (pFaction) pcReplacement = pFaction->GetObjectID();
                    break;
                case MACRO_RANK:
                    if (pFaction) {
                        if (pActor->GetFactionRank() < 0) pcReplacement = pFaction->m_aacRankNames[0];
                        else pcReplacement = pFaction->m_aacRankNames[pActor->GetFactionRank()];
                    }
                    break;
                case MACRO_CELL:
                    pcReplacement = g_pDataHandler->GetCurrentCell()->GetObjectID();
                    break;
                case MACRO_PLAYER_NAME:
                    pcReplacement = pPlayer->GetName();
                    break;
                case MACRO_PLAYER_RACE:
                    pcReplacement = pPlayer->GetRace()->GetObjectID();
                    break;
                case MACRO_PLAYER_CLASS:
                    pcReplacement = pPlayer->GetClass()->GetObjectID();
                    break;
                case MACRO_PLAYER_RANK:
                    if (pFaction) {
                        if (pFaction->GetEffectivePlayerRank() < 0) pcReplacement = pFaction->m_aacRankNames[0];
                        else pcReplacement = pFaction->m_aacRankNames[pFaction->GetEffectivePlayerRank()];
                    }
                    break;
                case MACRO_PLAYER_NEXT_RANK:
                    if (pFaction) {
                        if (!pFaction->GetPlayerJoined()) {
                            pcReplacement = pFaction->m_aacRankNames[0];
                        } else if (pFaction->GetEffectivePlayerRank() == 9) {
                            pcReplacement = pFaction->m_aacRankNames[pFaction->GetEffectivePlayerRank()];
                        } else {
                            pcReplacement = pFaction->m_aacRankNames[pFaction->GetEffectivePlayerRank() + 1];
                        }
                    }
                    break;
                case MACRO_PLAYER_BOUNTY:
                    sprintf(pcBuffer, "%d", g_pWorldController->GetMobilePlayer()->GetBounty());
                    pcReplacement = pcBuffer;
                    break;
                case MACRO_ACTION_FIRST + ACTION_FORWARD:
                case MACRO_ACTION_FIRST + ACTION_BACK:
                case MACRO_ACTION_FIRST + ACTION_SLIDE_LEFT:
                case MACRO_ACTION_FIRST + ACTION_SLIDE_RIGHT:
                case MACRO_ACTION_FIRST + ACTION_USE:
                case MACRO_ACTION_FIRST + ACTION_ACTIVATE:
                case MACRO_ACTION_FIRST + ACTION_READY_ITEM:
                case MACRO_ACTION_FIRST + ACTION_READY_MAGIC:
                case MACRO_ACTION_FIRST + ACTION_CROUCH:
                case MACRO_ACTION_FIRST + ACTION_RUN:
                case MACRO_ACTION_FIRST + ACTION_ALWAYS_RUN:
                case MACRO_ACTION_FIRST + ACTION_AUTO_RUN:
                case MACRO_ACTION_FIRST + ACTION_JUMP:
                case MACRO_ACTION_FIRST + ACTION_NEXT_WEAPON:
                case MACRO_ACTION_FIRST + ACTION_PREV_WEAPON:
                case MACRO_ACTION_FIRST + ACTION_NEXT_SPELL:
                case MACRO_ACTION_FIRST + ACTION_PREV_SPELL:
                // ACTION_TOGGLE_POV uses the '%' fallback.
                case MACRO_ACTION_FIRST + ACTION_MENU_MODE:
                case MACRO_ACTION_FIRST + ACTION_JOURNAL:
                case MACRO_ACTION_FIRST + ACTION_REST:
                    sprintf(pcBuffer, "%s",
                            g_pWorldController->m_pInputController->GetBindingName(iMacro - MACRO_ACTION_FIRST));
                    pcReplacement = pcBuffer;
                    break;
                }

                if (pcReplacement) {
                    for (int j = 0; j < (int)strlen(pcReplacement); j++) {
                        if ((unsigned int)iWritten >= g_uiSubstitutedTextSize) GrowSubstitutionBuffer();
                        g_pcSubstitutedText[iWritten++] = pcReplacement[j];
                    }
                } else {
                    g_pcSubstitutedText[iWritten++] = '%';
                    if ((unsigned int)iWritten >= g_uiSubstitutedTextSize) GrowSubstitutionBuffer();
                }
            } else {
                int iEnd = i + 1;
                while (isalnum(pcText[iEnd]) || pcText[iEnd] == '-' || pcText[iEnd] == '_') iEnd++;
                int iLength = iEnd - i;
                strncpy(pcBuffer, pcText + i + 1, iLength);
                pcBuffer[iLength - 1] = 0;
                GlobalVariable* pGlobal = g_pDataHandler->GetNonDynamicData()->FindGlobalVariable(pcBuffer);
                if (pGlobal) {
                    i = iEnd - 1;
                    switch (pGlobal->m_cValueType) {
                    case 'l':
                    case 's':
                        sprintf(pcBuffer, "%.0f", pGlobal->m_fValue);
                        break;
                    case 'f':
                        sprintf(pcBuffer, "%.1f", pGlobal->m_fValue);
                        break;
                    }
                    for (int j = 0; j < (int)strlen(pcBuffer); j++) {
                        if ((unsigned int)iWritten >= g_uiSubstitutedTextSize) GrowSubstitutionBuffer();
                        g_pcSubstitutedText[iWritten] = pcBuffer[j];
                        iWritten++;
                    }
                } else {
                    g_pcSubstitutedText[iWritten++] = '%';
                    if ((unsigned int)iWritten >= g_uiSubstitutedTextSize) GrowSubstitutionBuffer();
                }
            }
        } else {
            g_pcSubstitutedText[iWritten++] = pcText[i];
            if ((unsigned int)iWritten >= g_uiSubstitutedTextSize) GrowSubstitutionBuffer();
        }
    }
    g_pcSubstitutedText[iWritten] = 0;
}
