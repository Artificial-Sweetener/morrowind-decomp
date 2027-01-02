#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <game/data_handler.h>
#include <game/game_setting.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/script.h>
#include <game/script_opcodes.h>
#include <game/ui.h>
#include <game/world_controller.h>

// The encoder writes its output with macros, like the bytecode of the
// compiler: the value of ENCODE_STRING_AS is evaluated twice.
#define ENCODE_BYTE(value) \
    m_acCommandBuffer[m_iUnknown068] = (value); \
    m_iUnknown068++;
#define ENCODE_WORD(value) \
    *(short*)&m_acCommandBuffer[m_iUnknown068] = (value); \
    m_iUnknown068 += 2;
#define ENCODE_STRING_AS(type, value) \
    { \
        type length = strlen(value); \
        if (length < 4) length = 4; \
        ENCODE_BYTE(length) \
        memcpy(&m_acCommandBuffer[m_iUnknown068], value, length); \
        m_iUnknown068 += length; \
    }
#define ENCODE_STRING(value) ENCODE_STRING_AS(int, value)

// Encodes an expression: every name is replaced by a letter for its kind and
// the variable index, opcode or ID; everything else is copied.
int ScriptCompiler::GetVariableType(const char* pcName) {
    int iLength = strlen(pcName);
    Reference* pSavedReference = m_pTargetReference;
    BaseObject* pSavedObject = m_pTargetObject;
    int i = 0;
    m_iUnknown068 = 0;
    int iLastOpcode = 0;
    memset(m_acCommandBuffer, 0, sizeof(m_acCommandBuffer));

    for (; i < iLength; i++) {
        if (isalpha(pcName[i]) || pcName[i] == '"') {
            int iTokenLength = 0;
            m_pTargetReference = 0;
            m_pTargetObject = 0;
            do {
                if (pcName[i] == '.') {
                    i++;
                    if (!_stricmp(m_acTokenBuffer, "Player")) {
                        m_pTargetReference = g_pWorldController->GetMobilePlayer()->GetReference();
                    }
                    if (!m_pTargetReference) {
                        m_pTargetReference = g_pDataHandler->GetNonDynamicData()->FindFirstInstanceOfObjectId(m_acTokenBuffer);
                        if (!m_pTargetReference) {
                            m_pTargetObject = g_pDataHandler->GetNonDynamicData()->FindScriptByName(m_acTokenBuffer);
                            if (!m_pTargetObject) {
                                ReportScriptError(this, "Script %s\nObject/Script ID (%s) not found in postfix on line %d.",
                                    m_kScriptHeader.m_szName, m_acTokenBuffer, m_iCurrentLine);
                                return 0;
                            }
                        }
                    }
                    m_acTokenBuffer[0] = 0;
                    iTokenLength = 0;
                } else if (pcName[i] == '"') {
                    i++;
                    const char* pcQuoted = &pcName[i];
                    while (pcName[i] != '"') i++;
                    ((char*)pcName)[i] = 0;
                    strcpy(m_acTokenBuffer, pcQuoted);
                    ((char*)pcName)[i] = '"';
                    i++;
                } else {
                    m_acTokenBuffer[iTokenLength++] = pcName[i++];
                    m_acTokenBuffer[iTokenLength] = 0;
                }
            } while (isalnum(pcName[i]) || pcName[i] == '.' || pcName[i] == '-' || pcName[i] == '_');

            int iVariable;
            char cType = ParseVariableReference(&iVariable, 0);
            if (cType) {
                if (m_pTargetReference) {
                    ENCODE_BYTE('r')
                    ENCODE_STRING(m_pTargetReference->m_pBaseObject->GetObjectID())
                } else if (m_pTargetObject) {
                    ENCODE_BYTE('m')
                    ENCODE_STRING(m_pTargetObject->GetObjectID())
                }
                ENCODE_BYTE(cType)
                if (cType == 'G') {
                    BaseObject* pGlobal = (BaseObject*)iVariable;
                    ENCODE_STRING_AS(char, pGlobal->GetObjectID())
                } else {
                    ENCODE_WORD(iVariable + 1)
                }
            } else {
                int iFunction = 0;
                while (iFunction < 445) {
                    if (!_stricmp(m_acTokenBuffer, g_akScriptFunctions[iFunction].m_pcName) ||
                        !_stricmp(m_acTokenBuffer, g_akScriptFunctions[iFunction].m_pcShortName)) {
                        int iOpcode = g_akScriptFunctions[iFunction].m_iOpCode;
                        ENCODE_BYTE('X')
                        iLastOpcode = iOpcode;
                        ENCODE_WORD(iOpcode)
                        switch (iOpcode) {
                        case SCRIPT_OP_GET_POS:
                        case SCRIPT_OP_SET_POS:
                        case SCRIPT_OP_GET_ANGLE:
                        case SCRIPT_OP_SET_ANGLE:
                        case SCRIPT_OP_GET_STARTING_POS:
                        case SCRIPT_OP_GET_STARTING_ANGLE: {
                            char cAxis = 0;
                            if (isalpha(pcName[i + 1])) {
                                cAxis = toupper(pcName[i + 1]);
                                i += 2;
                            } else if (isalpha(pcName[i + 2])) {
                                cAxis = toupper(pcName[i + 2]);
                                i += 3;
                            }
                            if (cAxis != 'X' && cAxis != 'Y' && cAxis != 'Z') {
                                ReportScriptError(this, "Script %s\nYou need to enter an axis (X,Y,Z) on line %d?\r\nCompiled script not saved!",
                                    m_kScriptHeader.m_szName, m_iCurrentLine);
                                return 0;
                            }
                            ENCODE_BYTE(cAxis)
                            break;
                        }
                        case SCRIPT_OP_RANDOM:
                            iVariable = 0;
                            if (isdigit(pcName[i + 1])) {
                                iVariable = atoi(&pcName[i + 1]);
                                i += 2;
                            } else if (isdigit(pcName[i + 2])) {
                                iVariable = atoi(&pcName[i + 2]);
                                i += 3;
                            }
                            if (!iVariable) {
                                ReportScriptError(this, "Script %s\nYou need to enter the max integer on line %d?\r\nCompiled script not saved!",
                                    m_kScriptHeader.m_szName, m_iCurrentLine);
                                return 0;
                            }
                            ENCODE_WORD(iVariable)
                            break;
                        case SCRIPT_OP_GET_EFFECT: {
                            if (isalpha(pcName[i + 1])) i++;
                            else if (isalpha(pcName[i + 2])) i += 2;
                            for (int iEffect = 0; iEffect < 143; iEffect++) {
                                const char* pcEffectName = g_akGameSettingInfo[g_aiMagicEffectNameSettings[iEffect]].m_pcName;
                                if (!_strnicmp(pcEffectName, &pcName[i], strlen(pcEffectName))) {
                                    i += strlen(pcEffectName);
                                    ENCODE_BYTE(iEffect)
                                    break;
                                }
                            }
                            break;
                        }
                        case SCRIPT_OP_GET_ARMOR_TYPE:
                            iVariable = -1;
                            if (isdigit(pcName[i + 1])) {
                                iVariable = atoi(&pcName[i + 1]);
                                i += 2;
                            } else if (isdigit(pcName[i + 2])) {
                                iVariable = atoi(&pcName[i + 2]);
                                i += 3;
                            }
                            if (iVariable == -1) {
                                ReportScriptError(this, "Script %s\nYou need to enter the armor part on line %d?\r\nCompiled script not saved!",
                                    m_kScriptHeader.m_szName, m_iCurrentLine);
                                return 0;
                            }
                            ENCODE_WORD(iVariable)
                            break;
                        }
                        goto copyDelimiter;
                    }
                    iFunction++;
                }

                if (g_pDataHandler->GetNonDynamicData()->FindScriptByName(m_acTokenBuffer)) {
                    ENCODE_BYTE('m')
                    ENCODE_STRING(m_acTokenBuffer)
                } else if (g_pDataHandler->GetNonDynamicData()->GetCellByName(m_acTokenBuffer)) {
                    ENCODE_BYTE('c')
                    ENCODE_STRING(m_acTokenBuffer)
                } else if (g_pDataHandler->GetNonDynamicData()->ResolveObject(m_acTokenBuffer)) {
                    // The functions that take the ID of a reference.
                    switch (iLastOpcode) {
                    case SCRIPT_OP_GET_DISTANCE:
                    case SCRIPT_OP_AI_ACTIVATE:
                    case SCRIPT_OP_GET_LINE_OF_SIGHT:
                    case SCRIPT_OP_GET_DETECTED:
                    case SCRIPT_OP_GET_TARGET:
                        ENCODE_BYTE('r')
                        break;
                    default:
                        ENCODE_BYTE('o')
                        break;
                    }
                    ENCODE_STRING(m_acTokenBuffer)
                } else if (g_pDataHandler->GetNonDynamicData()->FindFaction(m_acTokenBuffer)) {
                    ENCODE_BYTE('t')
                    ENCODE_STRING(m_acTokenBuffer)
                } else if (g_pDataHandler->GetNonDynamicData()->FindRace(m_acTokenBuffer)) {
                    ENCODE_BYTE('a')
                    ENCODE_STRING(m_acTokenBuffer)
                } else if (g_pDataHandler->GetNonDynamicData()->FindDialogue(m_acTokenBuffer)) {
                    ENCODE_BYTE('d')
                    ENCODE_STRING(m_acTokenBuffer)
                } else if (g_pDataHandler->GetNonDynamicData()->FindSound(m_acTokenBuffer)) {
                    ENCODE_BYTE('b')
                    ENCODE_STRING(m_acTokenBuffer)
                } else {
                    ReportScriptError(this, "Script %s\nSyntax Error Line %d.\r\nCould not find variable or function \"%s.\"",
                        m_kScriptHeader.m_szName, m_iCurrentLine, m_acTokenBuffer);
                    return 0;
                }
            }
        }
    copyDelimiter:
        ENCODE_BYTE(pcName[i])
    }
    m_pTargetReference = pSavedReference;
    m_pTargetObject = pSavedObject;
    return m_iUnknown068;
}
