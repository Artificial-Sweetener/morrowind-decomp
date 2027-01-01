// Decodes one script instruction and stores the operands for Script::Execute.
// Every case copies its operands in full, in the order used here: the compiler folds
// equal endings together, and both the case order and `break` against `return` decide
// which copies survive. See "Lessons from Script::FetchInstruction" in docs/vc6-idioms.md.
#include <ctype.h>
#include <string.h>
#include <game/data_handler.h>
#include <game/global_variable.h>
#include <game/mobile.h>
#include <game/reference.h>
#include <game/script.h>
#include <game/script_opcodes.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/world_controller.h>

extern char g_acScriptParamText[0x200];
extern char g_acScriptParamTypes[10];
extern int g_aiScriptParamValues[10];
extern float g_fScriptParamValue;
extern NiPoint3 g_kScriptParamPosition;
extern NiPoint3 g_kScriptParamOrientation;
extern unsigned char g_ucScriptParamAnimGroup;
extern int g_iScriptParamAnimStartFlag;
extern int g_iScriptParamAnimLoopCount;
extern int g_iScriptParamTextLength;         // 0x007cebb8: also the first numeric operand
extern int g_iScriptParamSecondLength;       // 0x007cebbc: also the second numeric operand
extern int g_iScriptMessageArgumentCount;    // 0x007cebc4
extern int g_iScriptMessageButtonCount;
extern const char* g_apcScriptMessageButtons[10];   // 0x007ce9f0

void ReportScriptError(Script* pScript, const char* pcFormat, ...);   // 0x004fd9c0

namespace {

template <class T>
inline T ReadOperand(Script* pScript, int iOffset) {
    return *reinterpret_cast<const T*>(pScript->m_pucMachineCode + iOffset);
}

inline void CopyOperandText(Script* pScript, int iOffset, char* pcText, int iLength) {
    memcpy(pcText, pScript->m_pucMachineCode + iOffset, iLength);
    pcText[iLength] = 0;
}

// SET, IF, ELSE IF and WHILE end the text before stepping over it; the functions after.
inline void FetchConditionText(Script* pScript) {
    g_iScriptParamTextLength = ReadOperand<char>(pScript, g_iScriptProgramCounter);
    ++g_iScriptProgramCounter;
    CopyOperandText(pScript, g_iScriptProgramCounter, g_acScriptParamText, g_iScriptParamTextLength);
    g_iScriptProgramCounter += g_iScriptParamTextLength;
}

inline void FetchScriptText(Script* pScript) {
    g_iScriptParamTextLength = ReadOperand<char>(pScript, g_iScriptProgramCounter);
    ++g_iScriptProgramCounter;
    memcpy(g_acScriptParamText, pScript->m_pucMachineCode + g_iScriptProgramCounter, g_iScriptParamTextLength);
    g_iScriptProgramCounter += g_iScriptParamTextLength;
    g_acScriptParamText[g_iScriptParamTextLength] = 0;
}

inline void FetchLongText(Script* pScript) {
    g_iScriptParamTextLength = ReadOperand<unsigned short>(pScript, g_iScriptProgramCounter);
    g_iScriptProgramCounter += sizeof(unsigned short);
    memcpy(g_acScriptParamText, pScript->m_pucMachineCode + g_iScriptProgramCounter, g_iScriptParamTextLength);
    g_iScriptProgramCounter += g_iScriptParamTextLength;
    g_acScriptParamText[g_iScriptParamTextLength] = 0;
}

template <class T>
inline T Fetch(Script* pScript) {
    T kValue = ReadOperand<T>(pScript, g_iScriptProgramCounter);
    g_iScriptProgramCounter += sizeof(T);
    return kValue;
}

// A number is stored as a float, or as a variable: type letter, 16-bit index, zero byte.
inline bool HasVariableOperand(Script* pScript, int iOffset) {
    return ReadOperand<char>(pScript, iOffset) > '9' && !ReadOperand<char>(pScript, iOffset + 3);
}

__forceinline float ReadScriptVariable(Script* pScript, int iOffset) {
    if (!g_pScriptLocalVariables) return 0.0f;
    int iIndex = ReadOperand<short>(pScript, iOffset + 1) - 1;
    g_iScriptOperand = iIndex;
    switch (ReadOperand<char>(pScript, iOffset)) {
    case 's':
        return (float)g_pScriptLocalVariables->m_psShortValues[iIndex];
    case 'l':
        return (float)g_pScriptLocalVariables->m_plLongValues[iIndex];
    case 'f':
        return g_pScriptLocalVariables->m_pfFloatValues[iIndex];
    case 'F':
    case 'L':
    case 'S':
        return reinterpret_cast<GlobalVariable*>(iIndex)->m_fValue;
    }
    return 0.0f;
}

// GetSquareRoot copies a global value through a local; otherwise as ReadScriptVariable.
__forceinline float ReadSquareRootVariable(Script* pScript, int iOffset) {
    if (!g_pScriptLocalVariables) return 0.0f;
    int iIndex = ReadOperand<short>(pScript, iOffset + 1) - 1;
    g_iScriptOperand = iIndex;
    switch (ReadOperand<char>(pScript, iOffset)) {
    case 's':
        return (float)g_pScriptLocalVariables->m_psShortValues[iIndex];
    case 'l':
        return (float)g_pScriptLocalVariables->m_plLongValues[iIndex];
    case 'f':
        return g_pScriptLocalVariables->m_pfFloatValues[iIndex];
    case 'F':
    case 'L':
    case 'S':
        {
            float fValue = reinterpret_cast<GlobalVariable*>(iIndex)->m_fValue;
            return fValue;
        }
    }
    return 0.0f;
}

inline void FetchNumber(Script* pScript, bool bResolveReferences, float& rfValue) {
    if (!bResolveReferences && HasVariableOperand(pScript, g_iScriptProgramCounter)) {
        if (!g_pScriptLocalVariables)
            rfValue = 0.0f;
        else
            rfValue = ReadScriptVariable(pScript, g_iScriptProgramCounter);
    } else {
        rfValue = ReadOperand<float>(pScript, g_iScriptProgramCounter);
    }
    g_iScriptProgramCounter += sizeof(float);
}

inline void FetchSecondText(Script* pScript, char* pcText) {
    g_iScriptParamSecondLength = ReadOperand<char>(pScript, g_iScriptProgramCounter);
    ++g_iScriptProgramCounter;
    memcpy(pcText, pScript->m_pucMachineCode + g_iScriptProgramCounter, g_iScriptParamSecondLength);
    g_iScriptProgramCounter += g_iScriptParamSecondLength;
    pcText[g_iScriptParamSecondLength] = 0;
}

inline void FetchMessageArguments(Script* pScript) {
    g_iScriptMessageArgumentCount = ReadOperand<char>(pScript, g_iScriptProgramCounter);
    ++g_iScriptProgramCounter;
    for (int i = 0; i < g_iScriptMessageArgumentCount; ++i) {
        g_acScriptParamTypes[i] = ReadOperand<char>(pScript, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        if (g_acScriptParamTypes[i] != 'G') {
            g_aiScriptParamValues[i] = ReadOperand<short>(pScript, g_iScriptProgramCounter) - 1;
            g_iScriptProgramCounter += sizeof(short);
        } else {
            char acGlobalName[32];
            g_iScriptParamTextLength = ReadOperand<char>(pScript, g_iScriptProgramCounter);
            ++g_iScriptProgramCounter;
            CopyOperandText(pScript, g_iScriptProgramCounter, acGlobalName, g_iScriptParamTextLength);
            GlobalVariable* pGlobal = g_pDataHandler->GetNonDynamicData()->FindGlobalVariable(acGlobalName);
            g_acScriptParamTypes[i] = (char)toupper(pGlobal->m_cValueType);
            g_iScriptProgramCounter += g_iScriptParamTextLength;
            g_aiScriptParamValues[i] = (int)pGlobal;
        }
    }
}

inline void FetchMessageButtons(Script* pScript) {
    memset(g_apcScriptMessageButtons, 0, sizeof(g_apcScriptMessageButtons));
    g_iScriptMessageButtonCount = ReadOperand<char>(pScript, g_iScriptProgramCounter);
    ++g_iScriptProgramCounter;
    for (int i = 0; i < g_iScriptMessageButtonCount; ++i) {
        g_iScriptParamTextLength = ReadOperand<char>(pScript, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        g_apcScriptMessageButtons[i] = (const char*)(pScript->m_pucMachineCode + g_iScriptProgramCounter);
        g_iScriptProgramCounter += g_iScriptParamTextLength;
    }
}

}   // namespace

void Script::FetchInstruction(bool bResolveReferences) {   // 0x00500510
    char* pcSecondary = g_kThreadSafeStringBuffer.GetSecondary();
    char* pcScratch = g_kThreadSafeStringBuffer.Get();
    g_iScriptOpCode = ReadOperand<short>(this, g_iScriptProgramCounter);
    g_iScriptProgramCounter += sizeof(short);
    g_pScriptVariableReference = 0;
    g_pScriptVariableScript = 0;

    int i;
    switch (g_iScriptOpCode) {
    case SCRIPT_OP_SET:
        g_cScriptOperandType = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        switch (g_cScriptOperandType) {
        case 'm':
        case 'r':
            g_iScriptParamTextLength = ReadOperand<char>(this, g_iScriptProgramCounter);
            ++g_iScriptProgramCounter;
            CopyOperandText(this, g_iScriptProgramCounter, g_acScriptParamText, g_iScriptParamTextLength);
            g_iScriptParamSecondLength = ReadOperand<char>(this, g_iScriptProgramCounter);
            ++g_iScriptProgramCounter;
            return;
        case 'R':
            g_iScriptParamTextLength = ReadOperand<char>(this, g_iScriptProgramCounter);
            ++g_iScriptProgramCounter;
            g_pScriptVariableReference = ReadOperand<Reference*>(this, g_iScriptProgramCounter);
            g_iScriptProgramCounter += g_iScriptParamTextLength;
            g_cScriptOperandType = ReadOperand<char>(this, g_iScriptProgramCounter);
            ++g_iScriptProgramCounter;
            break;
        case 'M':
            g_iScriptParamTextLength = ReadOperand<char>(this, g_iScriptProgramCounter);
            ++g_iScriptProgramCounter;
            g_pScriptVariableScript = ReadOperand<Script*>(this, g_iScriptProgramCounter);
            g_iScriptProgramCounter += g_iScriptParamTextLength;
            g_cScriptOperandType = ReadOperand<char>(this, g_iScriptProgramCounter);
            ++g_iScriptProgramCounter;
            break;
        }
        switch (g_cScriptOperandType) {
        case 'G':
            g_iScriptParamTextLength = ReadOperand<char>(this, g_iScriptProgramCounter);
            ++g_iScriptProgramCounter;
            CopyOperandText(this, g_iScriptProgramCounter, g_acScriptParamText, g_iScriptParamTextLength);
            g_iScriptProgramCounter += g_iScriptParamTextLength;
            g_iScriptParamSecondLength = ReadOperand<char>(this, g_iScriptProgramCounter);
            ++g_iScriptProgramCounter;
            return;
        case 'F':
        case 'L':
        case 'S':
            g_iScriptParamTextLength = ReadOperand<char>(this, g_iScriptProgramCounter);
            ++g_iScriptProgramCounter;
            g_iScriptOperand = ReadOperand<int>(this, g_iScriptProgramCounter);
            g_iScriptProgramCounter += g_iScriptParamTextLength;
            break;
        default:
            g_iScriptOperand = ReadOperand<short>(this, g_iScriptProgramCounter) - 1;
            g_iScriptProgramCounter += sizeof(short);
            break;
        }
        FetchConditionText(this);
        return;

    case SCRIPT_OP_IF:
        if (!g_iScriptSkipCount) {
            if (g_aiScriptIfFlags[g_iScriptIfDepth]) ++g_iScriptIfDepth;
            g_aiScriptIfFlags[g_iScriptIfDepth] = 1;
        }
        // Fall through to the conditional operand.
    case SCRIPT_OP_ELSE_IF:
        g_iScriptBranchLength = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        FetchConditionText(this);
        return;

    case SCRIPT_OP_ELSE:
        g_iScriptBranchLength = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        return;

    case SCRIPT_OP_WHILE:
        if (!g_iScriptSkipCount) {
            if (g_aiScriptWhileFlags[g_iScriptWhileDepth]) ++g_iScriptWhileDepth;
            g_aiScriptWhileStarts[g_iScriptWhileDepth] = g_iScriptProgramCounter - sizeof(short);
            g_aiScriptWhileFlags[g_iScriptWhileDepth] = 1;
        }
        g_iScriptBranchLength = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        FetchConditionText(this);
        return;

    case SCRIPT_OP_REFERENCE:
        if (bResolveReferences) {
            g_iScriptParamTextLength = ReadOperand<char>(this, g_iScriptProgramCounter);
            ++g_iScriptProgramCounter;
            CopyOperandText(this, g_iScriptProgramCounter, g_acScriptParamText, g_iScriptParamTextLength);
            memset(m_pucMachineCode + g_iScriptProgramCounter, '@', g_iScriptParamTextLength);
            if (!_stricmp(g_acScriptParamText, "Player") || !_stricmp(g_acScriptParamText, "PlayerSaveGame")) {
                g_pScriptVariableReference = g_pWorldController->GetMobilePlayer()->m_pReference;
            } else {
                g_pScriptVariableReference =
                    g_pDataHandler->GetNonDynamicData()->FindFirstInstanceOfObjectId(g_acScriptParamText);
            }
            if (g_pScriptVariableReference) {
                *reinterpret_cast<Reference**>(m_pucMachineCode + g_iScriptProgramCounter) = g_pScriptVariableReference;
                g_iScriptProgramCounter += g_iScriptParamTextLength;
            } else {
                ReportScriptError(this, "Unable to find referenced object \"%s\" in script %s.", g_acScriptParamText,
                                  m_kHeader.m_szName);
            }
        } else {
            int iLength = ReadOperand<char>(this, g_iScriptProgramCounter);
            ++g_iScriptProgramCounter;
            g_iScriptParamTextLength = iLength;
            g_pScriptReference = ReadOperand<Reference*>(this, g_iScriptProgramCounter);
            g_pScriptBaseObject = g_pScriptReference->GetBaseObject();
            g_iScriptProgramCounter += iLength;
        }
        return;

    case SCRIPT_OP_SHOW:
        g_cScriptOperandType = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        switch (g_cScriptOperandType) {
        case 'R':
            g_pScriptVariableReference = ReadOperand<Reference*>(this, g_iScriptProgramCounter);
            g_iScriptProgramCounter += sizeof(Reference*);
            return;
        case 'M':
            g_pScriptVariableScript = ReadOperand<Script*>(this, g_iScriptProgramCounter);
            g_iScriptProgramCounter += sizeof(Script*);
            return;
        case 'F':
        case 'L':
        case 'S':
            g_iScriptOperand = ReadOperand<int>(this, g_iScriptProgramCounter);
            g_iScriptProgramCounter += sizeof(int);
            return;
        default:
            g_iScriptOperand = ReadOperand<short>(this, g_iScriptProgramCounter) - 1;
            g_iScriptProgramCounter += sizeof(short);
            return;
        }

    case SCRIPT_OP_CREATE_MAPS:
        FetchLongText(this);
        return;

    case SCRIPT_OP_MENU_TEST:
    case 0x10C9:   // Choice
        FetchLongText(this);
        return;

    case SCRIPT_OP_BETA_COMMENT:
        g_pScriptReference = ReadOperand<Reference*>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(Reference*);
        FetchLongText(this);
        return;

    case SCRIPT_OP_FIRST_FUNCTION: {   // MessageBox
        FetchLongText(this);
        memset(g_acScriptParamTypes, 0, sizeof(g_acScriptParamTypes));
        memset(g_aiScriptParamValues, 0, sizeof(g_aiScriptParamValues));

        FetchMessageArguments(this);
        FetchMessageButtons(this);
        return;
    }

    case 0x1004:   // Position
        g_kScriptParamPosition.x = Fetch<float>(this);
        g_kScriptParamPosition.y = Fetch<float>(this);
        g_kScriptParamPosition.z = Fetch<float>(this);
        g_kScriptParamOrientation.x = 0.0f;
        g_kScriptParamOrientation.y = 0.0f;
        g_kScriptParamOrientation.z = Fetch<float>(this) * 0.017453292f;
        return;

    case 0x1005:   // PositionCell
        g_kScriptParamPosition.x = Fetch<float>(this);
        g_kScriptParamPosition.y = Fetch<float>(this);
        g_kScriptParamPosition.z = Fetch<float>(this);
        g_kScriptParamOrientation.x = 0.0f;
        g_kScriptParamOrientation.y = 0.0f;
        g_kScriptParamOrientation.z = Fetch<float>(this) * 0.017453292f;
        FetchScriptText(this);
        return;

    case 0x1006:   // Move
    case 0x1007:   // Rotate
    case 0x1008:   // MoveWorld
    case 0x1009:   // RotateWorld
        g_cScriptOperandType = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        g_fScriptParamValue = Fetch<float>(this);
        return;

    case 0x100B:   // SetPos
    case 0x100D:   // SetAngle
        g_cScriptOperandType = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        FetchNumber(this, bResolveReferences, g_fScriptParamValue);
        return;

    case SCRIPT_OP_GET_POS:
    case SCRIPT_OP_GET_ANGLE:
    case SCRIPT_OP_GET_STARTING_POS:
    case SCRIPT_OP_GET_STARTING_ANGLE:
        g_cScriptOperandType = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        return;

    case 0x1014:   // PlayGroup
        g_ucScriptParamAnimGroup = m_pucMachineCode[g_iScriptProgramCounter];
        g_iScriptProgramCounter += sizeof(short);
        g_iScriptParamAnimStartFlag = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        return;

    case 0x1015:   // LoopGroup
        g_ucScriptParamAnimGroup = m_pucMachineCode[g_iScriptProgramCounter];
        g_iScriptProgramCounter += sizeof(short);
        g_iScriptParamAnimLoopCount = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        g_iScriptParamAnimStartFlag = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        return;

    // Single identifier operands. Leaving with `break` keeps this copy separate.
    case SCRIPT_OP_GET_DISTANCE:
    case 0x1002:   // PlaySound
    case 0x1003:   // StreamMusic
    case 0x1019:   // StartCombat
    case 0x101B:   // StartScript
    case 0x101C:   // StopScript
    case SCRIPT_OP_SCRIPT_RUNNING:
    case 0x1022:   // AddTopic
    case SCRIPT_OP_GET_JOURNAL_INDEX:
    case 0x10D6:   // CenterOnCell
    case SCRIPT_OP_HAS_SOUL_GEM:
    case 0x10EC:   // RemoveSoulGem
    case 0x10ED:   // DropSoulGem
    case SCRIPT_OP_GET_LINE_OF_SIGHT:
    case SCRIPT_OP_GET_ITEM_COUNT:
    case SCRIPT_OP_GET_DEAD_COUNT:
    case 0x110E:   // Equip
    case SCRIPT_OP_REPAIRED_ON_ME:
    case SCRIPT_OP_GET_PC_CELL:
    case SCRIPT_OP_HIT_ON_ME:
    case SCRIPT_OP_HIT_ATTEMPT_ON_ME:
    case SCRIPT_OP_ADD_SPELL:
    case SCRIPT_OP_REMOVE_SPELL:
    case SCRIPT_OP_GET_SPELL:
    case SCRIPT_OP_REMOVE_SPELL_EFFECTS:
    case SCRIPT_OP_GET_SPELL_EFFECTS:
    case 0x112C:   // PlaySound3D
    case 0x112E:   // PlayLoopSound3D
    case SCRIPT_OP_GET_RACE:
    case SCRIPT_OP_GET_DETECTED:
    case SCRIPT_OP_GET_TARGET:
    case 0x1151:   // StopSound
    case 0x1152:   // ShowMap
    case SCRIPT_OP_GET_SOUND_PLAYING:
    case SCRIPT_OP_HAS_ITEM_EQUIPPED:
        FetchScriptText(this);
        break;

    case 0x112B:   // PlaySoundVP
    case 0x112D:   // PlaySound3DVP
    case 0x112F:   // PlayLoopSound3DVP
        FetchScriptText(this);
        g_kScriptParamPosition.x = Fetch<float>(this);
        g_kScriptParamPosition.y = Fetch<float>(this);
        return;

    case 0x112A:   // CenterOnExterior
        g_iScriptParamTextLength = ReadOperand<char>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(short);
        g_iScriptParamSecondLength = ReadOperand<char>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(short);
        return;

    case 0x1162:   // Face
        g_kScriptParamPosition.x = Fetch<float>(this);
        g_kScriptParamPosition.y = Fetch<float>(this);
        return;

    case SCRIPT_OP_GET_SQUARE_ROOT: {
        float fValue;
        if (!bResolveReferences && HasVariableOperand(this, g_iScriptProgramCounter)) {
            if (!g_pScriptLocalVariables)
                fValue = 0.0f;
            else
                fValue = ReadSquareRootVariable(this, g_iScriptProgramCounter);
        } else {
            fValue = ReadOperand<float>(this, g_iScriptProgramCounter);
        }
        g_iScriptProgramCounter += sizeof(float);
        *(float*)&g_iScriptOperand = fValue;
        return;
    }

    // Numeric operands include the attribute and skill setters.
    case 0x1024:   // SetStrength
    case 0x1025:   // ModStrength
    case 0x1027:   // SetIntelligence
    case 0x1028:   // ModIntelligence
    case 0x102A:   // SetWillpower
    case 0x102B:   // ModWillpower
    case 0x102D:   // SetAgility
    case 0x102E:   // ModAgility
    case 0x1030:   // SetSpeed
    case 0x1031:   // ModSpeed
    case 0x1033:   // SetEndurance
    case 0x1034:   // ModEndurance
    case 0x1036:   // SetPersonality
    case 0x1037:   // ModPersonality
    case 0x1039:   // SetLuck
    case 0x103A:   // ModLuck
    case 0x103C:   // SetBlock
    case 0x103D:   // ModBlock
    case 0x103F:   // SetArmorer
    case 0x1040:   // ModArmorer
    case 0x1042:   // SetMediumArmor
    case 0x1043:   // ModMediumArmor
    case 0x1045:   // SetHeavyArmor
    case 0x1046:   // ModHeavyArmor
    case 0x1048:   // SetBluntWeapon
    case 0x1049:   // ModBluntWeapon
    case 0x104B:   // SetLongBlade
    case 0x104C:   // ModLongBlade
    case 0x104E:   // SetAxe
    case 0x104F:   // ModAxe
    case 0x1051:   // SetSpear
    case 0x1052:   // ModSpear
    case 0x1054:   // SetAthletics
    case 0x1055:   // ModAthletics
    case 0x1057:   // SetEnchant
    case 0x1058:   // ModEnchant
    case 0x105A:   // SetDestruction
    case 0x105B:   // ModDestruction
    case 0x105D:   // SetAlteration
    case 0x105E:   // ModAlteration
    case 0x1060:   // SetIllusion
    case 0x1061:   // ModIllusion
    case 0x1063:   // SetConjuration
    case 0x1064:   // ModConjuration
    case 0x1066:   // SetMysticism
    case 0x1067:   // ModMysticism
    case 0x1069:   // SetRestoration
    case 0x106A:   // ModRestoration
    case 0x106C:   // SetAlchemy
    case 0x106D:   // ModAlchemy
    case 0x106F:   // SetUnarmored
    case 0x1070:   // ModUnarmored
    case 0x1072:   // SetSecurity
    case 0x1073:   // ModSecurity
    case 0x1075:   // SetSneak
    case 0x1076:   // ModSneak
    case 0x1078:   // SetAcrobatics
    case 0x1079:   // ModAcrobatics
    case 0x107B:   // SetLightArmor
    case 0x107C:   // ModLightArmor
    case 0x107E:   // SetShortBlade
    case 0x107F:   // ModShortBlade
    case 0x1081:   // SetMarksman
    case 0x1082:   // ModMarksman
    case 0x1084:   // SetMercantile
    case 0x1085:   // ModMercantile
    case 0x1087:   // SetSpeechcraft
    case 0x1088:   // ModSpeechcraft
    case 0x108A:   // SetHandToHand
    case 0x108B:   // ModHandToHand
    case 0x108D:   // SetHealth
    case 0x108E:   // ModHealth
    case 0x1090:   // SetMagicka
    case 0x1091:   // ModMagicka
    case 0x1093:   // SetFatigue
    case 0x1094:   // ModFatigue
    case 0x1096:   // SetReputation
    case 0x1097:   // ModReputation
    case 0x1099:   // SetDisposition
    case 0x109A:   // ModDisposition
    case 0x109C:   // SetPCCrimeLevel
    case 0x109D:   // ModPCCrimeLevel
    case 0x10A3:   // SetAttackBonus
    case 0x10A4:   // ModAttackBonus
    case 0x10A6:   // SetDefendBonus
    case 0x10A7:   // ModDefendBonus
    case 0x10A9:   // SetResistMagicka
    case 0x10AA:   // ModResistMagicka
    case 0x10AC:   // SetResistFire
    case 0x10AD:   // ModResistFire
    case 0x10AF:   // SetResistFrost
    case 0x10B0:   // ModResistFrost
    case 0x10B2:   // SetResistShock
    case 0x10B3:   // ModResistShock
    case 0x10B5:   // SetResistDisease
    case 0x10B6:   // ModResistDisease
    case 0x10B8:   // SetResistBlight
    case 0x10B9:   // ModResistBlight
    case 0x10BB:   // SetResistCorprus
    case 0x10BC:   // ModResistCorprus
    case 0x10BE:   // SetResistPoison
    case 0x10BF:   // ModResistPoison
    case 0x10C1:   // SetResistParalysis
    case 0x10C2:   // ModResistParalysis
    case 0x10C4:   // SetChameleon
    case 0x10C5:   // ModChameleon
    case 0x10C7:   // SetResistNormalWeapons
    case 0x10C8:   // ModResistNormalWeapons
    case 0x1100:   // SetFight
    case 0x1101:   // ModFight
    case 0x1103:   // SetFlee
    case 0x1104:   // ModFlee
    case 0x1106:   // SetAlarm
    case 0x1107:   // ModAlarm
    case 0x1109:   // SetHello
    case 0x110A:   // ModHello
    case 0x1130:   // FadeOut
    case 0x1131:   // FadeIn
    case 0x1132:   // ModCurrentHealth
    case 0x1133:   // ModCurrentMagicka
    case 0x1134:   // ModCurrentFatigue
    case 0x1135:   // HurtStandingActor
    case 0x1168:   // SetWaterBreathing
    case 0x1169:   // ModWaterBreathing
    case 0x116B:   // SetWaterWalking
    case 0x116C:   // ModWaterWalking
    case 0x116E:   // SetSwimSpeed
    case 0x116F:   // ModSwimSpeed
    case 0x1171:   // SetSuperJump
    case 0x1172:   // ModSuperJump
    case 0x1174:   // SetFlying
    case 0x1175:   // ModFlying
    case 0x1177:   // SetArmorBonus
    case 0x1178:   // ModArmorBonus
    case 0x117A:   // SetCastPenalty
    case 0x117B:   // ModCastPenalty
    case 0x117D:   // SetSilence
    case 0x117E:   // ModSilence
    case 0x1180:   // SetBlindness
    case 0x1181:   // ModBlindness
    case 0x1183:   // SetParalysis
    case 0x1184:   // ModParalysis
    case 0x1186:   // SetInvisible
    case 0x1187:   // ModInvisible
    case 0x118E:   // SetScale
    case 0x118F:   // ModScale
    case 0x1191:   // SetWaterLevel
    case 0x1192:   // ModWaterLevel
    case 0x11A5:   // HurtCollidingActor
    case 0x11B1:   // SetPCVisionBonus
    case 0x11B2:   // ModPCVisionBonus
        FetchNumber(this, bResolveReferences, g_fScriptParamValue);
        return;

    case 0x1145:   // FadeTo
        g_iScriptParamTextLength = ReadOperand<int>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(int);
        g_fScriptParamValue = ReadOperand<float>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(float);
        return;

    case SCRIPT_OP_RANDOM:
    case 0x1122:   // RemoveEffects
    case 0x1136:   // Lock
    case SCRIPT_OP_GET_EFFECT:
    case 0x1156:   // SetLevel
    case SCRIPT_OP_GET_ARMOR_TYPE:
    case 0x11AB:   // SetDelete
        g_iScriptOperand = ReadOperand<short>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(short);
        return;

    case SCRIPT_OP_JOURNAL:
    case 0x11AA: {   // SetJournalIndex
        FetchScriptText(this);
        const int iOffset = g_iScriptProgramCounter;
        if (!bResolveReferences) {
            const char* pcOperand = (const char*)m_pucMachineCode + iOffset;
            if (pcOperand[2] != -1 && pcOperand[3] != -1) {
                if (!g_pScriptLocalVariables) {
                    g_iScriptOperand = 0;
                    g_iScriptProgramCounter += sizeof(int);
                    return;
                }
                g_iScriptOperand = (int)ReadScriptVariable(this, iOffset);
                g_iScriptProgramCounter += sizeof(int);
                return;
            }
        }
        g_iScriptOperand = ReadOperand<short>(this, iOffset);
        g_iScriptProgramCounter += sizeof(int);
        return;
    }

    case 0x10D4:   // AddItem
    case 0x10D5:   // RemoveItem
    case 0x110D:   // Drop
    case 0x1124:   // ChangeWeather
        FetchScriptText(this);
        g_iScriptOperand = ReadOperand<unsigned short>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(unsigned short);
        return;

    case 0x1195: {   // PlaceItem
        FetchScriptText(this);
        FetchNumber(this, bResolveReferences, g_kScriptParamPosition.x);
        FetchNumber(this, bResolveReferences, g_kScriptParamPosition.y);
        FetchNumber(this, bResolveReferences, g_kScriptParamPosition.z);
        FetchNumber(this, bResolveReferences, g_fScriptParamValue);
        return;
    }

    case 0x1196: {   // PlaceItemCell
        FetchScriptText(this);
        FetchSecondText(this, pcSecondary);
        FetchNumber(this, bResolveReferences, g_kScriptParamPosition.x);
        FetchNumber(this, bResolveReferences, g_kScriptParamPosition.y);
        FetchNumber(this, bResolveReferences, g_kScriptParamPosition.z);
        if (!bResolveReferences && HasVariableOperand(this, g_iScriptProgramCounter)) {
            if (!g_pScriptLocalVariables)
                g_fScriptParamValue = 0.0f;
            else
                g_fScriptParamValue = ReadScriptVariable(this, g_iScriptProgramCounter);
            g_iScriptProgramCounter += sizeof(float);
            return;
        }
        g_fScriptParamValue = Fetch<float>(this);
        return;
    }

    case 0x11A6:   // AddToLevCreature
    case 0x11A7:   // RemoveFromLevCreature
    case 0x11A8:   // AddToLevItem
    case 0x11A9:   // RemoveFromLevItem
        FetchScriptText(this);
        FetchSecondText(this, pcSecondary);
        g_kScriptParamPosition.x = Fetch<float>(this);
        return;

    case 0x10E6:   // PlaceAtPC
    case 0x11BA:   // PlaceAtMe
        FetchScriptText(this);
        g_iScriptOperand = ReadOperand<short>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(short);
        g_kScriptParamPosition.x = Fetch<float>(this);
        g_kScriptParamPosition.y = (float)ReadOperand<short>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(short);
        return;

    case 0x11AD:   // ExplodeSpell
        FetchScriptText(this);
        return;

    case 0x10EB:   // AddSoulGem
    case 0x1123:   // Cast
        FetchScriptText(this);
        g_iScriptParamSecondLength = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        goto CopySecondText;   // The original jumps into the copy that Say makes.

    case 0x10D8:   // SetPCFacRep
    case 0x10D9:   // ModPCFacRep
        g_fScriptParamValue = ReadOperand<float>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(float);
        // Fall through to the optional faction name.
    case SCRIPT_OP_PC_EXPELLED:
    case 0x10D0:   // PCRaiseRank
    case 0x10D1:   // PCLowerRank
    case 0x10D2:   // PCExpell
    case 0x10D3:   // PCClearExpelled
    case 0x10D7:   // GetPCFacRep
    case SCRIPT_OP_GET_PC_RANK:
    case 0x113B:   // PCJoinFaction
        g_iScriptParamTextLength = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        g_acScriptParamText[g_iScriptParamTextLength] = 0;
        if (g_iScriptParamTextLength) {
            memcpy(g_acScriptParamText, m_pucMachineCode + g_iScriptProgramCounter, g_iScriptParamTextLength);
            g_iScriptProgramCounter += g_iScriptParamTextLength;
        }
        return;

    case SCRIPT_OP_AI_ACTIVATE:
        FetchScriptText(this);
        g_cScriptOperandType = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        return;

    case 0x10F4:   // AIEscort
    case 0x10F6:   // AIFollow
        FetchScriptText(this);
        g_iScriptOperand = ReadOperand<short>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(short);
        g_kScriptParamPosition.x = Fetch<float>(this);
        g_kScriptParamPosition.y = Fetch<float>(this);
        g_kScriptParamPosition.z = Fetch<float>(this);
        g_cScriptOperandType = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        return;

    case 0x10F5:   // AIEscortCell
    case 0x10F7:   // AIFollowCell
        FetchScriptText(this);
        FetchSecondText(this, pcSecondary);
        g_iScriptOperand = ReadOperand<short>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(short);
        g_kScriptParamPosition.x = Fetch<float>(this);
        g_kScriptParamPosition.y = Fetch<float>(this);
        g_kScriptParamPosition.z = Fetch<float>(this);
        g_cScriptOperandType = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        return;

    case 0x10F8:   // AITravel
        g_kScriptParamPosition.x = Fetch<float>(this);
        g_kScriptParamPosition.y = Fetch<float>(this);
        g_kScriptParamPosition.z = Fetch<float>(this);
        g_cScriptOperandType = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        return;

    case 0x10F9:   // AIWander
        g_kScriptParamPosition.x = Fetch<float>(this);
        g_kScriptParamPosition.y = Fetch<float>(this);
        g_kScriptParamPosition.z = Fetch<float>(this);
        memset(g_apcScriptMessageButtons, 0, sizeof(g_apcScriptMessageButtons));
        g_iScriptMessageButtonCount = ReadOperand<char>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(short);
        for (i = 0; i < g_iScriptMessageButtonCount; ++i) {
            *(unsigned short*)&g_apcScriptMessageButtons[i] =
                ReadOperand<unsigned short>(this, g_iScriptProgramCounter);
            g_iScriptProgramCounter += sizeof(short);
        }
        g_cScriptOperandType = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        return;

    case 0x1110:   // SetFactionReaction
    case 0x1111:   // ModFactionReaction
    case 0x1153:   // GetFactionReaction
        FetchScriptText(this);
        FetchSecondText(this, pcSecondary);
        g_iScriptOperand = ReadOperand<short>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(short);
        return;

    case 0x111B:   // Say
        FetchScriptText(this);
        g_iScriptParamSecondLength = ReadOperand<short>(this, g_iScriptProgramCounter);
        g_iScriptProgramCounter += sizeof(short);
    CopySecondText:
        memcpy(pcSecondary, m_pucMachineCode + g_iScriptProgramCounter, g_iScriptParamSecondLength);
        g_iScriptProgramCounter += g_iScriptParamSecondLength;
        pcSecondary[g_iScriptParamSecondLength] = 0;
        return;

    case 0x1125:   // ModRegion
        FetchScriptText(this);
        if (m_pSourceMod && m_pSourceMod->m_fVersion < 1.3f) {
            memset(pcScratch, 0, 10);
            memcpy(pcScratch, m_pucMachineCode + g_iScriptProgramCounter, 8);
            g_iScriptProgramCounter += 8;
        } else {
            memcpy(pcScratch, m_pucMachineCode + g_iScriptProgramCounter, 10);
            g_iScriptProgramCounter += 10;
        }
        return;

    case 0x1155:   // PlayBink
        FetchScriptText(this);
        g_cScriptOperandType = ReadOperand<char>(this, g_iScriptProgramCounter);
        ++g_iScriptProgramCounter;
        return;
    }
}
