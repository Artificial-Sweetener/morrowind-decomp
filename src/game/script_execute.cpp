// Script::Execute (0x005028a0): runs a compiled script. Each pass of its loop
// decodes one instruction and carries it out: the statements here, the script
// functions in executeScriptOpCode. Many of the statements are the console's
// debugging commands.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <game/anim_group.h>
#include <game/animation_data.h>
#include <game/cell.h>
#include <game/data_handler.h>
#include <game/debug.h>
#include <game/dialogue.h>
#include <game/game.h>
#include <game/global_variable.h>
#include <game/iterated_list.h>
#include <game/map_renderer.h>
#include <game/mob_manager.h>
#include <game/mobile.h>
#include <game/mobile_place.h>
#include <game/node_transform.h>
#include <game/npc.h>
#include <game/point_argument.h>
#include <game/reference.h>
#include <game/render_target.h>
#include <game/script.h>
#include <game/script_opcodes.h>
#include <game/shadow_manager.h>
#include <game/string_buffer.h>
#include <game/tes3_file.h>
#include <game/tree_window.h>
#include <game/ui.h>
#include <game/water_controller.h>
#include <game/weather_controller.h>
#include <game/world_controller.h>
#include <ni/NiClasses.h>

extern char g_acScriptParamText[0x200];      // 0x007ce6f8: the text operand; working name
extern NiPoint3 g_kScriptParamPosition;      // 0x007cea48: working name
extern int g_iRestEnabled;                   // 0x007d5bb8: working name
extern const char* g_apcExpressionErrors[];  // 0x00789abc: by InfixToPostfix::m_iError; working name

// The scene node of pItem on the actor that has it equipped, or null. Working name.
NiNode* GetEquippedItemNode(BaseObject* pItem, ItemData* pItemData, Reference* pWearer);   // 0x0050ec80
void SetCollisionBoxesShown(bool bShow);                  // 0x0041c780: of the cells' objects; working name
void CloseDialogueMenu();                                 // 0x005be5b0
void UpdateFogOfWar();                                    // 0x005eb340: working name
void UpdateInventoryCharacterImage(int iForce);           // 0x005cd2a0
void UI_JournalOpenTopic(Dialogue* pDialogue);            // 0x005d6650
void CellChange(PointArgument kPosition, PointArgument kOrientation, Cell* pCell, int iUnknown);   // 0x0045cef0

// Script::GetShortValue, GetLongValue and GetFloatValue as this file inlines
// them; the out-of-line copies are in script.cpp.
inline short Script::GetShortValue(unsigned int uiIndex, bool bUseLocalVars) {
    if (uiIndex >= m_kHeader.m_uiShortCount) {
        ReportWarning("Trying to access short %d in script %s when there are only %d local shorts.\r\n", uiIndex, m_kHeader.m_szName, m_kHeader.m_uiShortCount);
    }
    if (bUseLocalVars && g_pScriptLocalVariables) return g_pScriptLocalVariables->m_psShortValues[uiIndex];
    return m_kVarValues.m_psShortValues[uiIndex];
}

inline long Script::GetLongValue(unsigned int uiIndex, bool bUseLocalVars) {
    if (uiIndex >= m_kHeader.m_uiLongCount) {
        ReportWarning("Trying to access long %d in script %s when there are only %d local longs.\r\n", uiIndex, m_kHeader.m_szName, m_kHeader.m_uiLongCount);
    }
    if (bUseLocalVars && g_pScriptLocalVariables) return g_pScriptLocalVariables->m_plLongValues[uiIndex];
    return m_kVarValues.m_plLongValues[uiIndex];
}

inline float Script::GetFloatValue(unsigned int uiIndex, bool bUseLocalVars) {
    if (uiIndex >= m_kHeader.m_uiFloatCount) {
        ReportWarning("Trying to access float %d in script %s when there are only %d local floats.\r\n", uiIndex, m_kHeader.m_szName, m_kHeader.m_uiFloatCount);
    }
    if (bUseLocalVars && g_pScriptLocalVariables) return g_pScriptLocalVariables->m_pfFloatValues[uiIndex];
    return m_kVarValues.m_pfFloatValues[uiIndex];
}

inline void Script::SetShortValue(unsigned int uiIndex, short sValue) {
    if (uiIndex >= m_kHeader.m_uiShortCount) {
        ReportWarning("Trying to set short %d in script %s when there are only %d local shorts.\r\n", uiIndex, m_kHeader.m_szName, m_kHeader.m_uiShortCount);
    }
    m_kVarValues.m_psShortValues[uiIndex] = sValue;
}

inline void Script::SetLongValue(unsigned int uiIndex, long lValue) {
    if (uiIndex >= m_kHeader.m_uiLongCount) {
        ReportWarning("Trying to set long %d in script %s when there are only %d local longs.\r\n", uiIndex, m_kHeader.m_szName, m_kHeader.m_uiLongCount);
    }
    m_kVarValues.m_plLongValues[uiIndex] = lValue;
}

inline void Script::SetFloatValue(unsigned int uiIndex, float fValue) {
    if (uiIndex >= m_kHeader.m_uiFloatCount) {
        ReportWarning("Trying to set float %d in script %s when there are only %d local floats.\r\n", uiIndex, m_kHeader.m_szName, m_kHeader.m_uiFloatCount);
    }
    m_kVarValues.m_pfFloatValues[uiIndex] = fValue;
}

inline const char* Script::GetShortVarName(unsigned int uiIndex) {
    if (uiIndex >= m_kHeader.m_uiShortCount) {
        ReportWarning("Trying to access short %d in script %s when there are only %d local shorts.\r\n", uiIndex, m_kHeader.m_szName, m_kHeader.m_uiShortCount);
    }
    return m_ppcShortVarNames[uiIndex];
}

inline const char* Script::GetLongVarName(unsigned int uiIndex) {
    if (uiIndex >= m_kHeader.m_uiLongCount) {
        ReportWarning("Trying to access long %d in script %s when there are only %d local longs.\r\n", uiIndex, m_kHeader.m_szName, m_kHeader.m_uiLongCount);
    }
    return m_ppcLongVarNames[uiIndex];
}

inline const char* Script::GetFloatVarName(unsigned int uiIndex) {
    if (uiIndex >= m_kHeader.m_uiFloatCount) {
        ReportWarning("Trying to access float %d in script %s when there are only %d local floats.\r\n", uiIndex, m_kHeader.m_szName, m_kHeader.m_uiFloatCount);
    }
    return m_ppcFloatVarNames[uiIndex];
}

static inline WorldControllerRenderTarget* AsRenderTarget(char* pcStorage) { return (WorldControllerRenderTarget*)pcStorage; }

static inline Script* GetItemScript(Reference* pReference) { return (Script*)pReference->GetItemDataScript(); }

static inline float GetLength(const NiPoint3& kPt) {
    float fSquared = kPt.z * kPt.z + kPt.y * kPt.y + kPt.x * kPt.x;
    return (float)sqrt(fSquared);
}

static inline bool operator!=(const NiPoint3& kA, const NiPoint3& kB) { return kA.x != kB.x || kA.y != kB.y || kA.z != kB.z; }

// The second of the node's two velocities, in world space.
static inline const NiPoint3* GetWorldVelocity(NiNode* pNode) {
    return pNode->m_pkVelocities ? (const NiPoint3*)pNode->m_pkVelocities + 1 : &NiPoint3::ZERO;
}

void Script::Execute(Reference* pReference, ScriptVariables* pVariables, DialogueInfo* pInfo, Reference* pWearer) {
    if (!GetSharedStrings()) return;

    InfixToPostfix kExpression;
    ScriptVariables* pSavedVariables = g_pScriptLocalVariables;
    // Set by "->", whose reference holds for one instruction.
    bool bOtherReference = false;
    char* pcTrace = g_kThreadSafeStringBuffer.Get();

    g_iScriptSkipCount = 0;
    g_aiScriptIfFlags[0] = 0;
    g_aiScriptWhileFlags[0] = 0;
    g_iScriptIfDepth = 0;
    g_iScriptWhileDepth = 0;
    g_iScriptProgramCounter = 0;
    g_bScriptKeepUnmodified = false;
    g_pScriptReference = pReference;
    g_pScriptDialogueInfo = pInfo;
    g_pScriptWearer = pWearer;
    g_pScriptBaseObject = pReference ? pReference->m_pBaseObject : 0;
    g_pScriptLocalVariables = pVariables ? pVariables : &m_kVarValues;
    if (g_pScriptBaseObject && pReference && pWearer) {
        g_pScriptItemNode = GetEquippedItemNode(g_pScriptBaseObject, pReference->GetAttachedItemData(), pWearer);
    } else {
        g_pScriptItemNode = 0;
    }
    BaseObject* pSavedBaseObject = g_pScriptBaseObject;
    Reference* pSavedReference = g_pScriptReference;

    while (g_iScriptProgramCounter < (int)m_kHeader.m_uiDataSize) {
        g_pScriptShownGlobal = 0;
        g_iScriptOperand = 0;
        g_cScriptOperandType = 0;
        if (bOtherReference && g_iScriptOpCode != SCRIPT_OP_REFERENCE) {
            g_pScriptBaseObject = pSavedBaseObject;
            g_pScriptReference = pSavedReference;
            bOtherReference = false;
        }
        FetchInstruction(0);
        if (g_iScriptOpCode == SCRIPT_OP_REFERENCE) bOtherReference = true;
        if (g_iScriptSkipCount) {
            if (g_iScriptOpCode != SCRIPT_OP_REFERENCE) g_iScriptSkipCount--;
            continue;
        }

        if ((g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_SCRIPT_OUTPUT) && (g_pScriptLocalVariables->m_ucFlags & SCRIPT_FLAG_OUTPUT)) {
            if (g_iScriptOpCode >= SCRIPT_OP_BEGIN && g_iScriptOpCode < SCRIPT_OP_END_OF_STATEMENTS) {
                sprintf(pcTrace, "%s->%s", m_kHeader.m_szName, g_akScriptStatements[g_iScriptOpCode - SCRIPT_OP_BEGIN].m_pcName);
                DebugTrace(pcTrace);
                UI_ConsoleLogResult(pcTrace, false);
            } else if (g_iScriptOpCode >= SCRIPT_OP_FIRST_FUNCTION && g_iScriptOpCode < SCRIPT_OP_END_OF_FUNCTIONS) {
                sprintf(pcTrace, "%s->%s", m_kHeader.m_szName, g_akScriptFunctions[g_iScriptOpCode - SCRIPT_OP_FIRST_FUNCTION].m_pcName);
                DebugTrace(pcTrace);
                UI_ConsoleLogResult(pcTrace, false);
            }
        }

        switch (g_iScriptOpCode) {
        case SCRIPT_OP_SET: {
            double dValue = kExpression.Evaluate(g_acScriptParamText, this, sizeof(g_acScriptParamText));
            if (kExpression.m_iError) {
                ReportWarning("%s in %s.\r\nSet expression returned an error.\r\n", g_apcExpressionErrors[kExpression.m_iError], m_kHeader.m_szName);
                m_kHeader.m_uiDataSize = 0;
                g_pScriptLocalVariables = pSavedVariables;
                return;
            }
            switch (g_cScriptOperandType) {
            case 's':
                if (g_pScriptVariableReference) {
                    if (g_pScriptVariableReference->GetScriptVariables()) {
                        g_pScriptVariableReference->GetScriptVariables()->m_psShortValues[g_iScriptOperand] = (short)dValue;
                        if (!g_bScriptKeepUnmodified) g_pScriptVariableReference->SetObjectModified(true);
                    }
                    break;
                }
                if (g_pScriptVariableScript) {
                    g_pScriptVariableScript->SetShortValue(g_iScriptOperand, (short)dValue);
                } else {
                    g_pScriptLocalVariables->m_psShortValues[g_iScriptOperand] = (short)dValue;
                    if (pVariables && g_pScriptReference && !g_bScriptKeepUnmodified) g_pScriptReference->SetObjectModified(true);
                }
                break;
            case 'l':
                if (g_pScriptVariableReference) {
                    if (g_pScriptVariableReference->GetScriptVariables()) {
                        g_pScriptVariableReference->GetScriptVariables()->m_plLongValues[g_iScriptOperand] = (long)dValue;
                        if (!g_bScriptKeepUnmodified) g_pScriptVariableReference->SetObjectModified(true);
                    }
                    break;
                }
                if (g_pScriptVariableScript) {
                    g_pScriptVariableScript->SetLongValue(g_iScriptOperand, (long)dValue);
                } else {
                    g_pScriptLocalVariables->m_plLongValues[g_iScriptOperand] = (long)dValue;
                    if (pVariables && g_pScriptReference && !g_bScriptKeepUnmodified) g_pScriptReference->SetObjectModified(true);
                }
                break;
            case 'f':
                if (g_pScriptVariableReference) {
                    if (g_pScriptVariableReference->GetScriptVariables()) {
                        g_pScriptVariableReference->GetScriptVariables()->m_pfFloatValues[g_iScriptOperand] = (float)dValue;
                        if (!g_bScriptKeepUnmodified) g_pScriptVariableReference->SetObjectModified(true);
                    }
                    break;
                }
                if (g_pScriptVariableScript) {
                    g_pScriptVariableScript->SetFloatValue(g_iScriptOperand, (float)dValue);
                } else {
                    g_pScriptLocalVariables->m_pfFloatValues[g_iScriptOperand] = (float)dValue;
                    if (pVariables && g_pScriptReference && !g_bScriptKeepUnmodified) g_pScriptReference->SetObjectModified(true);
                }
                break;
            case 'S':
            case 'L':
            case 'F':
                ((GlobalVariable*)g_iScriptOperand)->SetFloatValue((float)dValue);
                break;
            }
            break;
        }
        case SCRIPT_OP_IF:
        case SCRIPT_OP_ELSE_IF:
            if (!(g_aiScriptIfFlags[g_iScriptIfDepth] & SCRIPT_BLOCK_TAKEN) && EvaluateCondition()) {
                g_aiScriptIfFlags[g_iScriptIfDepth] |= SCRIPT_BLOCK_TAKEN;
            } else {
                g_iScriptSkipCount += g_iScriptBranchLength;
            }
            break;
        case SCRIPT_OP_ELSE:
            if (!(g_aiScriptIfFlags[g_iScriptIfDepth] & SCRIPT_BLOCK_TAKEN)) {
                g_aiScriptIfFlags[g_iScriptIfDepth] |= SCRIPT_BLOCK_TAKEN;
            } else {
                g_iScriptSkipCount += g_iScriptBranchLength;
            }
            break;
        case SCRIPT_OP_END_IF:
            g_aiScriptIfFlags[g_iScriptIfDepth] = 0;
            if (g_iScriptIfDepth) g_iScriptIfDepth--;
            break;
        case SCRIPT_OP_WHILE:
            if (EvaluateCondition()) {
                g_aiScriptWhileFlags[g_iScriptWhileDepth] |= SCRIPT_BLOCK_TAKEN;
            } else {
                g_aiScriptWhileFlags[g_iScriptWhileDepth] &= ~SCRIPT_BLOCK_TAKEN;
                g_iScriptSkipCount += g_iScriptBranchLength;
            }
            break;
        case SCRIPT_OP_END_WHILE:
            if (g_aiScriptWhileFlags[g_iScriptWhileDepth] & SCRIPT_BLOCK_TAKEN) {
                g_iScriptProgramCounter = g_aiScriptWhileStarts[g_iScriptWhileDepth];
            }
            g_aiScriptWhileFlags[g_iScriptWhileDepth] = 0;
            if (g_iScriptWhileDepth) g_iScriptWhileDepth--;
            break;
        case SCRIPT_OP_SHOW:
            switch (g_cScriptOperandType) {
            case 's':
                if (g_pScriptVariableReference) {
                    ConsolePrintf(g_pWorldController, "%s->%s = %d", GetItemScript(g_pScriptVariableReference)->GetObjectID(),
                        GetItemScript(g_pScriptVariableReference)->GetShortVarName(g_iScriptOperand),
                        g_pScriptVariableReference->GetScriptVariables()->m_psShortValues[g_iScriptOperand]);
                } else if (g_pScriptVariableScript) {
                    ConsolePrintf(g_pWorldController, "%s->%s = %d", g_pScriptVariableScript->GetObjectID(),
                        g_pScriptVariableScript->GetShortVarName(g_iScriptOperand), g_pScriptVariableScript->GetShortValue(g_iScriptOperand, false));
                } else {
                    ConsolePrintf(g_pWorldController, "%s->%s = %d", GetItemScript(pReference)->GetObjectID(),
                        GetItemScript(pReference)->GetShortVarName(g_iScriptOperand), g_pScriptLocalVariables->m_psShortValues[g_iScriptOperand]);
                }
                break;
            case 'l':
                if (g_pScriptVariableReference) {
                    ConsolePrintf(g_pWorldController, "%s->%s = %d", GetItemScript(g_pScriptVariableReference)->GetObjectID(),
                        GetItemScript(g_pScriptVariableReference)->GetLongVarName(g_iScriptOperand),
                        g_pScriptVariableReference->GetScriptVariables()->m_plLongValues[g_iScriptOperand]);
                } else if (g_pScriptVariableScript) {
                    ConsolePrintf(g_pWorldController, "%s->%s = %d", g_pScriptVariableScript->GetObjectID(),
                        g_pScriptVariableScript->GetLongVarName(g_iScriptOperand), g_pScriptVariableScript->GetLongValue(g_iScriptOperand, false));
                } else {
                    ConsolePrintf(g_pWorldController, "%s->%s = %d", GetItemScript(pReference)->GetObjectID(),
                        GetItemScript(pReference)->GetLongVarName(g_iScriptOperand), g_pScriptLocalVariables->m_plLongValues[g_iScriptOperand]);
                }
                break;
            case 'f':
                if (g_pScriptVariableReference) {
                    ConsolePrintf(g_pWorldController, "%s->%s = %0.4f", GetItemScript(g_pScriptVariableReference)->GetObjectID(),
                        GetItemScript(g_pScriptVariableReference)->GetFloatVarName(g_iScriptOperand),
                        g_pScriptVariableReference->GetScriptVariables()->m_pfFloatValues[g_iScriptOperand]);
                } else if (g_pScriptVariableScript) {
                    // The original's mistake: it reads a long, and prints that as a float.
                    ConsolePrintf(g_pWorldController, "%s->%s = %0.4f", g_pScriptVariableScript->GetObjectID(),
                        g_pScriptVariableScript->GetFloatVarName(g_iScriptOperand), g_pScriptVariableScript->GetLongValue(g_iScriptOperand, false));
                } else {
                    ConsolePrintf(g_pWorldController, "%s->%s = %0.4f", GetItemScript(pReference)->GetObjectID(),
                        GetItemScript(pReference)->GetFloatVarName(g_iScriptOperand), g_pScriptLocalVariables->m_pfFloatValues[g_iScriptOperand]);
                }
                break;
            case 'S':
                g_pScriptShownGlobal = (GlobalVariable*)g_iScriptOperand;
                ConsolePrintf(g_pWorldController, "%s = %d", g_pScriptShownGlobal->GetObjectID(), (short)g_pScriptShownGlobal->GetFloatValue());
                break;
            case 'L':
                g_pScriptShownGlobal = (GlobalVariable*)g_iScriptOperand;
                ConsolePrintf(g_pWorldController, "%s = %d", g_pScriptShownGlobal->GetObjectID(), (long)g_pScriptShownGlobal->GetFloatValue());
                // No break in the original: a long global is printed twice.
            case 'F':
                g_pScriptShownGlobal = (GlobalVariable*)g_iScriptOperand;
                ConsolePrintf(g_pWorldController, "%s = %0.4f", g_pScriptShownGlobal->GetObjectID(), g_pScriptShownGlobal->GetFloatValue());
                break;
            }
            break;
        case SCRIPT_OP_SHOW_VARS:
            if (pReference && GetItemScript(pReference)) {
                Script* pScript = GetItemScript(pReference);
                if (!pScript->m_kHeader.m_uiShortCount && !pScript->m_kHeader.m_uiLongCount && !pScript->m_kHeader.m_uiFloatCount) {
                    ConsolePrintf(g_pWorldController, "No variables in script %s", pScript->GetObjectID());
                } else {
                    unsigned int i;
                    for (i = 0; i < pScript->m_kHeader.m_uiShortCount; i++) {
                        ConsolePrintf(g_pWorldController, "%s->%s = %d", pScript->GetObjectID(), pScript->GetShortVarName(i), g_pScriptLocalVariables->m_psShortValues[i]);
                    }
                    for (i = 0; i < pScript->m_kHeader.m_uiLongCount; i++) {
                        ConsolePrintf(g_pWorldController, "%s->%s = %d", pScript->GetObjectID(), pScript->GetLongVarName(i), g_pScriptLocalVariables->m_plLongValues[i]);
                    }
                    for (i = 0; i < pScript->m_kHeader.m_uiFloatCount; i++) {
                        ConsolePrintf(g_pWorldController, "%s->%s = %0.4f", pScript->GetObjectID(), pScript->GetFloatVarName(i), g_pScriptLocalVariables->m_pfFloatValues[i]);
                    }
                }
            } else {
                IteratedList* pGlobals = g_pDataHandler->GetNonDynamicData()->GetGlobals();
                if (pGlobals->m_uiCount) ConsolePrintf(g_pWorldController, "--- Global Variables -----------------------------");
                IteratedList::Node* pNode;
                for (pNode = pGlobals->GetFirst(); pNode; pNode = pGlobals->GetNext()) {
                    GlobalVariable* pGlobal = (GlobalVariable*)pNode->m_pData;
                    g_pScriptShownGlobal = pGlobal;
                    switch (pGlobal->m_cValueType) {
                    case 's': ConsolePrintf(g_pWorldController, "%s = %d", pGlobal->GetObjectID(), (short)pGlobal->GetFloatValue()); break;
                    case 'l': ConsolePrintf(g_pWorldController, "%s = %d", pGlobal->GetObjectID(), (long)pGlobal->GetFloatValue()); break;
                    case 'f': ConsolePrintf(g_pWorldController, "%s = %0.4f", pGlobal->GetObjectID(), pGlobal->GetFloatValue()); break;
                    }
                }
                IteratedList* pScripts = g_pWorldController->m_pGlobalScripts;
                if (pScripts->m_uiCount) ConsolePrintf(g_pWorldController, "--- Global Scripts -------------------------------");
                for (pNode = pScripts->GetFirst(); pNode; pNode = pScripts->GetNext()) {
                    GlobalScript* pGlobal = (GlobalScript*)pNode->m_pData;
                    if (!pGlobal->m_pScript->m_kHeader.m_uiShortCount && !pGlobal->m_pScript->m_kHeader.m_uiLongCount && !pGlobal->m_pScript->m_kHeader.m_uiFloatCount) {
                        ConsolePrintf(g_pWorldController, "No variables in script %s", pGlobal->m_pScript->GetObjectID());
                    } else {
                        unsigned int i;
                        for (i = 0; i < pGlobal->m_pScript->m_kHeader.m_uiShortCount; i++) {
                            ConsolePrintf(g_pWorldController, "%s->%s = %d", pGlobal->m_pScript->GetObjectID(), pGlobal->m_pScript->GetShortVarName(i), pGlobal->m_pScript->GetShortValue(i, false));
                        }
                        for (i = 0; i < pGlobal->m_pScript->m_kHeader.m_uiLongCount; i++) {
                            ConsolePrintf(g_pWorldController, "%s->%s = %d", pGlobal->m_pScript->GetObjectID(), pGlobal->m_pScript->GetLongVarName(i), pGlobal->m_pScript->GetLongValue(i, false));
                        }
                        for (i = 0; i < pGlobal->m_pScript->m_kHeader.m_uiFloatCount; i++) {
                            ConsolePrintf(g_pWorldController, "%s->%s = %0.4f", pGlobal->m_pScript->GetObjectID(), pGlobal->m_pScript->GetFloatVarName(i), pGlobal->m_pScript->GetFloatValue(i, false));
                        }
                    }
                }
            }
            break;
        case SCRIPT_OP_SHOW_ANIM:
            if (g_pScriptReference && g_pScriptReference->GetAttachedAnimationData()) {
                AnimationData* pAnimation = g_pScriptReference->GetAttachedAnimationData();
                MobileObject* pMobile = g_pScriptReference->GetAttachedMobileObject();
                if (pMobile && pMobile->IsActor()) {
                    ConsolePrintf(g_pWorldController, "--- Actor Variables -----------------------------");
                    ConsolePrintf(g_pWorldController, "Attacked = %d", pMobile->GetFlagAttacked());
                    ConsolePrintf(g_pWorldController, "Weapon Drawn %d, Spell Ready %d", pMobile->GetFlagWeaponDrawn(), pMobile->GetFlagSpellReadied());
                }
                ConsolePrintf(g_pWorldController, "--- Animation -------------------------------");
                NiPoint3 kDelta;
                pAnimation->GetMovementDelta(&kDelta, false, false);
                if (pMobile && pMobile->IsActor() && pMobile->m_pReference->GetSceneNode()) {
                    const NiPoint3* pVelocity = GetWorldVelocity(pMobile->m_pReference->GetSceneGraphNode());
                    ConsolePrintf(g_pWorldController, "Move %.2f Attack %.2f Delta %.2f Velocity %.2f", pAnimation->GetMovementSpeed(),
                        pAnimation->GetWeaponSpeed(), GetLength(kDelta), GetLength(*pVelocity));
                } else {
                    ConsolePrintf(g_pWorldController, "Move %.2f Attack %.2f Delta %.2f", pAnimation->GetMovementSpeed(), pAnimation->GetWeaponSpeed(), GetLength(kDelta));
                }
                if (pAnimation->GetCurrentGroup(0) != ANIM_GROUP_NO_GROUP) {
                    ConsolePrintf(g_pWorldController, "Lower Body: %s (%.1f)", g_apcAnimationGroupNames[pAnimation->GetCurrentGroup(0)], pAnimation->m_afTiming[0]);
                }
                if (pAnimation->GetCurrentGroup(1) != ANIM_GROUP_NO_GROUP) {
                    ConsolePrintf(g_pWorldController, "Upper Body: %s (%.1f)", g_apcAnimationGroupNames[pAnimation->GetCurrentGroup(1)], pAnimation->m_afTiming[1]);
                }
                if (pAnimation->GetCurrentGroup(2) != ANIM_GROUP_NO_GROUP) {
                    ConsolePrintf(g_pWorldController, "Left Arm:   %s (%.1f)", g_apcAnimationGroupNames[pAnimation->GetCurrentGroup(2)], pAnimation->m_afTiming[2]);
                }
            }
            break;
        case SCRIPT_OP_TOGGLE_STATS:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_SHOW_COMBAT_STATS;
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_SHOW_MAGIC_STATS;
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_SHOW_DIALOGUE_STATS;
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_SHOW_KILL_STATS;
            if (g_bScriptFromConsole) {
                ConsolePrintf(g_pWorldController, "Combat Stats -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_SHOW_COMBAT_STATS) ? "On" : "Off");
                ConsolePrintf(g_pWorldController, "Magic Stats -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_SHOW_MAGIC_STATS) ? "On" : "Off");
                ConsolePrintf(g_pWorldController, "Dialogue Stats -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_SHOW_DIALOGUE_STATS) ? "On" : "Off");
                ConsolePrintf(g_pWorldController, "Kill Stats -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_SHOW_KILL_STATS) ? "On" : "Off");
            }
            break;
        case SCRIPT_OP_TOGGLE_COMBAT_STATS:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_SHOW_COMBAT_STATS;
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Combat Stats -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_SHOW_COMBAT_STATS) ? "On" : "Off");
            break;
        case SCRIPT_OP_TOGGLE_MAGIC_STATS:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_SHOW_MAGIC_STATS;
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Magic Stats -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_SHOW_MAGIC_STATS) ? "On" : "Off");
            break;
        case SCRIPT_OP_TOGGLE_DIALOGUE_STATS:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_SHOW_DIALOGUE_STATS;
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Dialogue Stats -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_SHOW_DIALOGUE_STATS) ? "On" : "Off");
            break;
        case SCRIPT_OP_TOGGLE_KILL_STATS:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_SHOW_KILL_STATS;
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Kill Stats -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_SHOW_KILL_STATS) ? "On" : "Off");
            break;
        case SCRIPT_OP_TOGGLE_SCRIPTS:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_SCRIPTS_DISABLED;
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Scripts -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_SCRIPTS_DISABLED) ? "Off" : "On");
            break;
        case SCRIPT_OP_TOGGLE_LIGHTS:
            break;
        case SCRIPT_OP_TOGGLE_GOD_MODE:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_GOD_MODE;
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "God Mode -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_GOD_MODE) ? "On" : "Off");
            break;
        case SCRIPT_OP_TOGGLE_AI:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_AI_DISABLED;
            g_pWorldController->m_cDisableAI = (g_pWorldController->m_pMenuController->m_uiGameplayFlags >> 3) & 1;
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "AI -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_AI_DISABLED) ? "Off" : "On");
            break;
        case SCRIPT_OP_RESET_ACTORS:
            g_pWorldController->m_pMobManager->m_pProcessManager->ResetActors();
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Actors Reset");
            break;
        case SCRIPT_OP_TOGGLE_BORDERS:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_BORDERS;
            if (!g_pDataHandler->m_pCurrentInteriorCell) {
                if (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_BORDERS) {
                    g_pDataHandler->SetDisplayCellBorders(true);
                } else {
                    g_pDataHandler->SetDisplayCellBorders(false);
                }
            }
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Borders -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_BORDERS) ? "On" : "Off");
            break;
        case SCRIPT_OP_TOGGLE_SKY:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_SKY_DISABLED;
            if (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_SKY_DISABLED) {
                g_pWorldController->m_pWeatherController->DisableSky();
            } else {
                g_pWorldController->m_pWeatherController->EnableSky();
            }
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Sky -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_SKY_DISABLED) ? "Off" : "On");
            break;
        case SCRIPT_OP_TOGGLE_WATER:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_WATER_DISABLED;
            if (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_WATER_DISABLED) {
                g_pDataHandler->GetWaterController()->m_spWaterNode->SetAppCulled(true);
            } else {
                g_pDataHandler->GetWaterController()->m_spWaterNode->SetAppCulled(false);
            }
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Water -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_WATER_DISABLED) ? "Off" : "On");
            break;
        case SCRIPT_OP_TOGGLE_WORLD:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_WORLD_DISABLED;
            if (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_WORLD_DISABLED) {
                g_pDataHandler->m_pWorldObjectRoot->SetAppCulled(true);
                g_pDataHandler->m_pWorldPickObjectRoot->SetAppCulled(true);
                g_pDataHandler->m_pWorldLandscapeRoot->SetAppCulled(true);
            } else {
                g_pDataHandler->m_pWorldObjectRoot->SetAppCulled(false);
                g_pDataHandler->m_pWorldPickObjectRoot->SetAppCulled(false);
                g_pDataHandler->m_pWorldLandscapeRoot->SetAppCulled(false);
            }
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "World -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_WORLD_DISABLED) ? "Off" : "On");
            break;
        case SCRIPT_OP_TOGGLE_WIREFRAME:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_WIREFRAME;
            if (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_WIREFRAME) {
                g_pGame->m_pWireframeProperty->SetWireframe(true);
            } else {
                g_pGame->m_pWireframeProperty->SetWireframe(false);
            }
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Wireframe -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_WIREFRAME) ? "On" : "Off");
            break;
        case SCRIPT_OP_TOGGLE_COLLISION:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_COLLISION_DISABLED;
            if (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_COLLISION_DISABLED) {
                g_pWorldController->m_bCollisionEnabled = false;
                g_pWorldController->m_pMobManager->ResetConstantVelocities();
            } else {
                g_pWorldController->m_bCollisionEnabled = true;
                g_pWorldController->m_pMobManager->ClampAllActors();
            }
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Collision -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_COLLISION_DISABLED) ? "Off" : "On");
            break;
        case SCRIPT_OP_TOGGLE_COLLISION_BOXES:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_COLLISION_BOXES;
            if (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_COLLISION_BOXES) {
                g_pDataHandler->SetActorCollisionBoxesDisplay(true, true);
                g_pWorldController->m_bShowActorCollisionBoxes = true;
                SetCollisionBoxesShown(g_pWorldController->m_bShowActorCollisionBoxes);
            } else {
                g_pDataHandler->SetActorCollisionBoxesDisplay(false, true);
                g_pWorldController->m_bShowActorCollisionBoxes = false;
                SetCollisionBoxesShown(g_pWorldController->m_bShowActorCollisionBoxes);
            }
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Collision Boxes -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_COLLISION_BOXES) ? "On" : "Off");
            break;
        case SCRIPT_OP_TOGGLE_COLLISION_GRID:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_COLLISION_GRID;
            if (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_COLLISION_GRID) {
                g_pGame->m_pCollideString->SetAppCulled(false);
            } else {
                g_pGame->m_pCollideString->SetAppCulled(true);
            }
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Collision Grid -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_COLLISION_GRID) ? "On" : "Off");
            break;
        case SCRIPT_OP_TOGGLE_DEBUG_TEXT:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_DEBUG_TEXT;
            if (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_DEBUG_TEXT) {
                g_pGame->m_pDebugRoot->SetAppCulled(false);
            } else {
                g_pGame->m_pDebugRoot->SetAppCulled(true);
            }
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Debug Text -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_DEBUG_TEXT) ? "On" : "Off");
            break;
        case SCRIPT_OP_TOGGLE_TEXTURE_STRING:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_TEXTURE_STRING;
            if (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_TEXTURE_STRING) {
                g_pGame->m_pTextureString->SetAppCulled(false);
            } else {
                g_pGame->m_pTextureString->SetAppCulled(true);
            }
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Texture String -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_TEXTURE_STRING) ? "On" : "Off");
            break;
        case SCRIPT_OP_TOGGLE_GRID:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_GRID;
            if (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_GRID) {
                g_pGame->m_pGridString->SetAppCulled(false);
                g_pDataHandler->m_bUpdateGridString = true;
            } else {
                g_pGame->m_pGridString->SetAppCulled(true);
            }
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Grid -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_GRID) ? "On" : "Off");
            break;
        case SCRIPT_OP_TOGGLE_MENUS:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_MENUS_DISABLED;
            if (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_MENUS_DISABLED) {
                g_pWorldController->m_pMenuController->HideAllMenus();
                CloseDialogueMenu();
            }
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Menus -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_MENUS_DISABLED) ? "Off" : "On");
            break;
        case SCRIPT_OP_STOP_CELL_TEST:
            if (g_pDataHandler->m_bCellTestRunning) {
                g_pDataHandler->CreateMaps(CELL_TEST_STOP, 0);
                if (g_pWorldController->m_bShadows) {
                    g_pWorldController->m_pShadowManager->SetUseRealtimeShadows(true);
                    g_pWorldController->m_pShadowManager->Unmark();
                }
            }
            break;
        case SCRIPT_OP_TEST_CELLS:
            if (!g_pDataHandler->m_bCellTestRunning) {
                g_pWorldController->m_pShadowManager->SetUseRealtimeShadows(false);
                g_pDataHandler->CreateMaps(CELL_TEST_EXTERIORS, 0);
            }
            break;
        case SCRIPT_OP_TEST_INTERIOR_CELLS:
            if (!g_pDataHandler->m_bCellTestRunning) {
                g_pWorldController->m_pShadowManager->SetUseRealtimeShadows(false);
                g_pDataHandler->CreateMaps(CELL_TEST_INTERIORS, 0);
            }
            break;
        case SCRIPT_OP_TEST_THREAD_CELLS:
            if (!g_pDataHandler->m_bCellTestRunning) {
                g_pWorldController->m_pShadowManager->SetUseRealtimeShadows(false);
                g_pDataHandler->CreateMaps(CELL_TEST_THREAD, 0);
            }
            break;
        case SCRIPT_OP_TEST_MODELS:
            g_pDataHandler->m_pNonDynamicData->TestModels();
            break;
        case SCRIPT_OP_SHOW_SCENE_GRAPH:
            if (g_pGame->m_pSceneGraphWindow) delete g_pGame->m_pSceneGraphWindow;
            g_pfnTreeWindowCommand = OnSceneGraphCommand;
            g_pGame->m_pSceneGraphWindow = new TreeWindow(g_pWorldController->m_hInstance, g_pWorldController->m_hWndParent,
                g_pWorldController->m_kWorldCamera.m_spRoot, "Morrowind World Scene Graph", 0x80000000, 0x80000000, 800, 600);
            g_pGame->m_pSceneGraphWindow->AddTree(g_pWorldController->m_kArmCamera.m_spRoot, "Morrowind Arm Scene Graph");
            g_pGame->m_pSceneGraphWindow->AddTree(g_pWorldController->m_kMenuCamera.m_spRoot, "Morrowind Menu Scene Graph");
            g_pGame->m_pSceneGraphWindow->AddTree(AsRenderTarget(g_pWorldController->m_aCharacterRenderTarget)->GetSceneRoot(), "Morrowind Inventory Scene Graph");
            g_pGame->m_pSceneGraphWindow->AddTree(AsRenderTarget(g_pWorldController->m_aMapRenderTargetHead)->GetSceneRoot(), "Morrowind Map Scene Graph");
            g_pGame->m_pSceneGraphWindow->AddTree(g_pWorldController->m_kShadowCamera.m_spRoot, "Morrowind Shadow Scene Graph");
            break;
        case SCRIPT_OP_RETURN:
            g_pScriptLocalVariables = pSavedVariables;
            return;
        case SCRIPT_OP_TOGGLE_SCRIPT_OUTPUT:
            if (g_iScriptCompileMode == SCRIPT_COMPILE_CONSOLE) {
                g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_SCRIPT_OUTPUT;
                if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Script Output -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_SCRIPT_OUTPUT) ? "On" : "Off");
            } else if (g_pScriptLocalVariables->m_ucFlags & SCRIPT_FLAG_OUTPUT) {
                g_pScriptLocalVariables->m_ucFlags = 0;
            } else {
                g_pScriptLocalVariables->m_ucFlags |= SCRIPT_FLAG_OUTPUT;
            }
            break;
        case SCRIPT_OP_MENU_TEST:
            g_pWorldController->m_pMenuController->RunMenuTest(g_acScriptParamText);
            break;
        case SCRIPT_OP_MOVE_ONE_TO_ONE:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_MOVE_ONE_TO_ONE;
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Move one to one -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_MOVE_ONE_TO_ONE) ? "On" : "Off");
            break;
        case SCRIPT_OP_TOGGLE_VANITY_MODE:
            if (!g_pWorldController->GetMobilePlayer()->m_bVanityDisabled) {
                if (g_pWorldController->GetMobilePlayer()->GetVanityState() == 2) {
                    g_pWorldController->GetMobilePlayer()->SetVanityState(0);
                } else {
                    g_pWorldController->GetMobilePlayer()->SetVanityState(2);
                }
                if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Vanity Mode -> %s", (g_pWorldController->GetMobilePlayer()->GetVanityState()) ? "On" : "Off");
            } else if (g_bScriptFromConsole) {
                ConsolePrintf(g_pWorldController, "No.");
            }
            break;
        case SCRIPT_OP_BETA_COMMENT:
            if (g_pScriptReference) WriteBetaComment();
            break;
        case SCRIPT_OP_CREATE_MAPS: {
            TES3File* pFile = g_pDataHandler->m_pNonDynamicData->GetGameFile(g_acScriptParamText);
            if (pFile) g_pDataHandler->CreateMaps(CELL_TEST_CREATE_MAPS, (const char*)pFile);
            break;
        }
        case SCRIPT_OP_PURGE_TEXTURES:
            ((MapRenderer*)g_pWorldController->m_pRenderer)->PurgeAllTextures(0);
            UpdateInventoryCharacterImage(0);
            g_pDataHandler->RedrawMap();
            break;
        case SCRIPT_OP_FIX_ME: {
            NiPoint3 kPosition;
            NPC* pPlayerBase = ((NPCInstance*)g_pWorldController->GetMobilePlayer()->m_pNPCInstance)->m_pNPC;
            g_kScriptParamPosition = *GetPlacePositionNearPlayer(&kPosition, pPlayerBase, 128.0f, 5);
            if (g_kScriptParamPosition != *g_pWorldController->GetMobilePlayer()->GetReferencePosition()) {
                CellChange(g_kScriptParamPosition, g_pWorldController->GetMobilePlayer()->GetReference()->GetPlacement()->m_kOrientation, g_pDataHandler->GetCurrentCell(), 1);
            }
            break;
        }
        case SCRIPT_OP_TOGGLE_LOAD_FADE:
            g_pDataHandler->m_bUseCellTransitionFader = !g_pDataHandler->m_bUseCellTransitionFader;
            break;
        case SCRIPT_OP_SHOW_GROUP:
            if (g_pScriptReference) {
                MobileActor* pMobile = (MobileActor*)g_pScriptReference->GetAttachedMobileObject();
                if (pMobile->IsActor()) {
                    IteratedList* pFriends = pMobile->GetFriendlyActorList();
                    IteratedList::Node* pCursor = pFriends->m_pCursor;
                    for (IteratedList::Node* pNode = pFriends->GetFirst(); pNode; pNode = pFriends->GetNext()) {
                        MobileActor* pFriend = (MobileActor*)pNode->m_pData;
                        if (pFriend) ConsolePrintf(g_pWorldController, "%s", pFriend->GetReference()->m_pBaseObject->GetObjectID());
                    }
                    pFriends->m_pCursor = pCursor;
                }
            }
            break;
        case SCRIPT_OP_SHOW_TARGETS:
            if (g_pScriptReference) {
                MobileActor* pMobile = (MobileActor*)g_pScriptReference->GetAttachedMobileObject();
                if (pMobile->IsActor()) {
                    IteratedList* pTargets = &pMobile->m_kListTargetActors;
                    IteratedList::Node* pCursor = pTargets->m_pCursor;
                    for (IteratedList::Node* pNode = pTargets->GetFirst(); pNode; pNode = pTargets->GetNext()) {
                        MobileActor* pTarget = (MobileActor*)pNode->m_pData;
                        if (pTarget) ConsolePrintf(g_pWorldController, "%s", pTarget->GetReference()->m_pBaseObject->GetObjectID());
                    }
                    pTargets->m_pCursor = pCursor;
                }
            }
            break;
        case SCRIPT_OP_HELP:
            ConsolePrintf(g_pWorldController, "BC\t\t- beta comment");
            ConsolePrintf(g_pWorldController, "PT\t\t- purge textures");
            ConsolePrintf(g_pWorldController, "RA\t\t- reset actors");
            ConsolePrintf(g_pWorldController, "SA\t\t- show animation");
            ConsolePrintf(g_pWorldController, "SG\t\t- show group");
            ConsolePrintf(g_pWorldController, "ST\t\t- show targets");
            ConsolePrintf(g_pWorldController, "SV\t\t- show variables");
            ConsolePrintf(g_pWorldController, "TB\t\t- toggle borders");
            ConsolePrintf(g_pWorldController, "TG\t\t- toggle grid");
            ConsolePrintf(g_pWorldController, "TL\t\t- toggle lights");
            ConsolePrintf(g_pWorldController, "TM\t\t- toggle menus");
            ConsolePrintf(g_pWorldController, "TS\t\t- toggle sky");
            ConsolePrintf(g_pWorldController, "TW\t\t- toggle world");
            ConsolePrintf(g_pWorldController, "ORI\t- output reference info");
            ConsolePrintf(g_pWorldController, "SCT\t- stop cell test");
            ConsolePrintf(g_pWorldController, "SSG\t- show scene graph");
            ConsolePrintf(g_pWorldController, "T3D\t- test models");
            ConsolePrintf(g_pWorldController, "TAI\t- toggle AI");
            ConsolePrintf(g_pWorldController, "TCB\t- toggle collision boxes");
            ConsolePrintf(g_pWorldController, "TCG\t- toggle collision grid");
            ConsolePrintf(g_pWorldController, "TCL\t- toggle collision");
            ConsolePrintf(g_pWorldController, "TCS\t- toggle combat stats");
            ConsolePrintf(g_pWorldController, "TFH\t- toggle full help");
            ConsolePrintf(g_pWorldController, "TDS\t- toggle dialog stats");
            ConsolePrintf(g_pWorldController, "TDT\t- toggle debug text");
            ConsolePrintf(g_pWorldController, "TGM\t- toggle god mode");
            ConsolePrintf(g_pWorldController, "TKS\t- toggle kill stats");
            ConsolePrintf(g_pWorldController, "TLF\t- toggle load fade");
            ConsolePrintf(g_pWorldController, "TMS\t- toggle magic stats");
            ConsolePrintf(g_pWorldController, "TPG\t- toggle path grid display");
            ConsolePrintf(g_pWorldController, "TSO\t- toggle script output");
            ConsolePrintf(g_pWorldController, "TST\t- toggle stats");
            ConsolePrintf(g_pWorldController, "TTS\t- toggle texture string");
            ConsolePrintf(g_pWorldController, "TVM\t- toggle vanity mode");
            ConsolePrintf(g_pWorldController, "TWA\t- toggle water");
            ConsolePrintf(g_pWorldController, "TWF\t- toggle wireframe");
            ConsolePrintf(g_pWorldController, "MOTO\t- move one to one");
            ConsolePrintf(g_pWorldController, "TFOW\t- toggle fog of war");
            ConsolePrintf(g_pWorldController, "FixMe\t- Fix Me");
            ConsolePrintf(g_pWorldController, "TestCells\t- start exterior cell test");
            ConsolePrintf(g_pWorldController, "TestInteriorCells\t- start interior cell test");
            ConsolePrintf(g_pWorldController, "ToggleScripts - toggle scripts");
            break;
        case SCRIPT_OP_TOGGLE_PATH_GRID: {
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_SHOW_PATH_GRID;
            bool bShow = (g_pWorldController->m_pMenuController->m_uiGameplayFlags >> 23) & 1;
            if (g_pDataHandler->m_pCurrentInteriorCell) {
                PathGrid* pGrid = g_pDataHandler->m_pCurrentInteriorCell->GetPathGrid();
                if (pGrid) {
                    if (bShow) pGrid->Show();
                    else pGrid->Hide();
                }
            } else {
                for (int iX = 0; iX < 3; iX++) {
                    for (int iY = 0; iY < 3; iY++) {
                        Cell* pCell = g_pDataHandler->GetExteriorCellData(iX, iY)->m_pCell;
                        if (pCell) {
                            PathGrid* pGrid = pCell->GetPathGrid();
                            if (pGrid) {
                                if (bShow) pGrid->Show();
                                else pGrid->Hide();
                            }
                        }
                    }
                }
            }
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "PathGrids -> %s", bShow ? "Displayed" : "Hidden");
            break;
        }
        case SCRIPT_OP_TOGGLE_FULL_HELP:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_FULL_HELP;
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Full help -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_FULL_HELP) ? "On" : "Off");
            break;
        case SCRIPT_OP_TOGGLE_FOG_OF_WAR:
            g_pWorldController->m_pMenuController->m_uiGameplayFlags ^= GAMEPLAY_FLAG_FOG_OF_WAR_DISABLED;
            UpdateFogOfWar();
            if (g_bScriptFromConsole) ConsolePrintf(g_pWorldController, "Fog of War -> %s", (g_pWorldController->m_pMenuController->GetGameplayFlags() & GAMEPLAY_FLAG_FOG_OF_WAR_DISABLED) ? "Off" : "On");
            break;
        case SCRIPT_OP_OUTPUT_REF_INFO: {
            Reference* pSelected = g_pScriptReference;
            if (pSelected) {
                ConsolePrintf(g_pWorldController, "----------------------------");
                ConsolePrintf(g_pWorldController, "Reference - %s", pSelected->m_pBaseObject->GetObjectID());
                ConsolePrintf(g_pWorldController, "  virtidx - %i", pSelected->GetSourceID());
                ConsolePrintf(g_pWorldController, "  physidx - %i", pSelected->GetTargetID());
                if (pSelected->GetSourceMod()) {
                    ConsolePrintf(g_pWorldController, "  file - %s", pSelected->GetSourceMod()->m_szFileName);
                } else {
                    ConsolePrintf(g_pWorldController, "  file - None");
                }
                Cell* pCell = pSelected->GetCell();
                if (pCell) {
                    if (pCell->IsInterior()) {
                        ConsolePrintf(g_pWorldController, "  cell - %s", pCell->GetObjectID());
                    } else {
                        ConsolePrintf(g_pWorldController, "  cell - %s (%i, %i)", pCell->GetObjectID(), pCell->GetExteriorGridX(), pCell->GetExteriorGridY());
                    }
                } else {
                    ConsolePrintf(g_pWorldController, "  cell - None");
                }
                NiNode* pSceneNode = pSelected->GetSceneNode();
                if (pSceneNode) {
                    if (!NODE_TRANSFORM(pSceneNode)->GetParent()) ConsolePrintf(g_pWorldController, "  3D   - Detached");
                    if (pSceneNode->GetAppCulled()) ConsolePrintf(g_pWorldController, "  3D   - Culled");
                } else {
                    ConsolePrintf(g_pWorldController, "  3D   - None");
                }
                if (pSelected->GetLeveledBaseReference()) {
                    Reference* pSpawner = pSelected->GetLeveledBaseReference();
                    ConsolePrintf(g_pWorldController, "LevelCrea - %s", pSpawner->m_pBaseObject->GetObjectID());
                    ConsolePrintf(g_pWorldController, "  virtidx - %i", pSpawner->GetSourceID());
                    ConsolePrintf(g_pWorldController, "  physidx - %i", pSpawner->GetTargetID());
                    if (pSpawner->GetSourceMod()) {
                        ConsolePrintf(g_pWorldController, "  file - %s", pSpawner->GetSourceMod()->m_szFileName);
                    } else {
                        ConsolePrintf(g_pWorldController, "  file - None");
                    }
                    pCell = pSpawner->GetCell();
                    if (pCell) {
                        if (pCell->IsInterior()) {
                            ConsolePrintf(g_pWorldController, "  cell - %s", pCell->GetObjectID());
                        } else {
                            ConsolePrintf(g_pWorldController, "  cell - %s (%i, %i)", pCell->GetObjectID(), pCell->GetExteriorGridX(), pCell->GetExteriorGridY());
                        }
                    } else {
                        ConsolePrintf(g_pWorldController, "  cell - None");
                    }
                }
                ConsolePrintf(g_pWorldController, "----------------------------");
            } else {
                ConsolePrintf(g_pWorldController, "OutputRefInfo requires a selected reference.");
            }
            break;
        }
        case SCRIPT_OP_OUTPUT_REF_COUNTS:
            g_pDataHandler->m_pNonDynamicData->OutputRefCounts();
            break;
        case SCRIPT_OP_OUTPUT_OBJ_COUNTS:
            g_pDataHandler->m_pNonDynamicData->OutputObjCounts();
            break;
        case SCRIPT_OP_FILL_JOURNAL: {
            // Gives the player every topic and every journal entry.
            IteratedList* pDialogues = g_pDataHandler->GetNonDynamicData()->m_pDialogues;
            MobilePlayer* pPlayer = g_pWorldController->GetMobilePlayer();
            Actor* pPlayerInstance = pPlayer->m_pNPCInstance;
            for (IteratedList::Node* pNode = pDialogues->GetFirst(); pNode; pNode = pDialogues->GetNext()) {
                Dialogue* pDialogue = (Dialogue*)pNode->m_pData;
                IteratedList::Node* pCursor = pDialogues->m_pCursor;
                switch (pDialogue->m_ucType) {
                case DIALOGUE_TOPIC:
                    g_pWorldController->GetMobilePlayer()->AddTopic(pDialogue);
                case DIALOGUE_JOURNAL:
                    ConsolePrintf(g_pWorldController, pDialogue->GetTopicName());
                    g_pGame->RenderNextFrame(1);
                    IteratedList* pInfos = &pDialogue->m_kInfos;
                    for (IteratedList::Node* pInfoNode = pInfos->GetFirst(); pInfoNode; pInfoNode = pInfos->GetNext()) {
                        DialogueInfo* pResponse = (DialogueInfo*)pInfoNode->m_pData;
                        switch (pDialogue->m_ucType) {
                        case DIALOGUE_TOPIC:
                            pResponse->SetFirstHeardFrom(pPlayerInstance);
                            break;
                        case DIALOGUE_JOURNAL: {
                            IteratedList::Node* pInfoCursor = pInfos->m_pCursor;
                            pDialogue->AddToJournal(pResponse->m_iDispositionOrJournalIndex, pPlayer);
                            pInfos->m_pCursor = pInfoCursor;
                            break;
                        }
                        }
                    }
                    if (pDialogue->m_ucType == DIALOGUE_TOPIC) UI_JournalOpenTopic(pDialogue);
                    break;
                }
                pDialogues->m_pCursor = pCursor;
            }
            break;
        }
        case SCRIPT_OP_FILL_MAP: {
            // The exterior cells come first.
            int i = 0;
            for (Cell* pCell = g_pDataHandler->m_pNonDynamicData->GetCellByIndex(i); pCell; pCell = g_pDataHandler->m_pNonDynamicData->GetCellByIndex(++i)) {
                if (pCell->IsInterior()) break;
                if (strlen(pCell->GetNameOrEmpty())) {
                    ConsolePrintf(g_pWorldController, pCell->GetNameOrEmpty());
                    g_pGame->RenderNextFrame(1);
                    g_pDataHandler->GetNonDynamicData()->ShowLocationOnMap(pCell->GetNameOrEmpty());
                }
            }
            break;
        }
        case SCRIPT_OP_ENABLE_REST:
            g_iRestEnabled = 1;
            break;
        default:
            if (g_iScriptOpCode >= SCRIPT_OP_FIRST_FUNCTION) {
                int iSavedCounter = g_iScriptProgramCounter;
                executeScriptOpCode(g_iScriptOpCode, g_cScriptOperandType, (BaseObject*)g_iScriptOperand);
                g_iScriptProgramCounter = iSavedCounter;
            }
            break;
        }
    }
    g_pScriptLocalVariables = pSavedVariables;
}
