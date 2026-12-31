// The formulas of the scripts: from the text the compiler reads to postfix, and
// from postfix to a number. infix_to_postfix.h describes the tokens.
// Parse needs the constructor ahead of it and the declarations of object_type.h: both
// decide how VC6 compiles it (docs/vc6-idioms.md, "Lessons from InfixToPostfix::Parse").
#include <stdlib.h>
#include <string.h>
#include <game/debug.h>
#include <game/global_variable.h>
#include <game/infix_to_postfix.h>
#include <game/object_type.h>
#include <game/reference.h>
#include <game/script.h>
#include <game/script_opcodes.h>

int IsIntegerString(const char* pcString);      // 0x0047b2d0
int IsFloatString(const char* pcString);        // 0x0047b330

struct OperatorPrecedence {
    char m_cOperator;
    char m_cPrecedence;
};
extern OperatorPrecedence g_akOperatorPrecedence[4];   // 0x00789ad8: "-" and "+" 1, "/" and "*" 2; working name

// How strongly an operator binds; 0 when it is none.
static inline char GetPrecedence(char cOperator) {
    for (int i = 0; i < 4; i++) {
        if (g_akOperatorPrecedence[i].m_cOperator == cOperator) return g_akOperatorPrecedence[i].m_cPrecedence;
    }
    return 0;
}

static inline bool IsFunctionOpcode(short sOpcode) {
    return sOpcode >= SCRIPT_OP_FIRST_FUNCTION && sOpcode < SCRIPT_OP_END_OF_FUNCTIONS;
}

template <class T, int SIZE> static inline void ClearStack(ExpressionStack<T, SIZE>& rkStack) {
    rkStack.m_iTop = -1;
}

#define SET_ERROR(iCode) \
    m_iError = iCode; \
    DebugTrace("%s", g_apcExpressionErrors[iCode]);

InfixToPostfix::InfixToPostfix() {   // 0x00478600
    m_iError = 0;
}

char* InfixToPostfix::Parse(const char* pcExpression, bool bCompiled) {   // 0x00478620
    m_iError = EXPRESSION_NO_ERROR;
    ClearStack(m_kOperators);
    ClearStack(m_kValues);

    // The length with the binary tokens as they are, and room for more minus signs.
    char* pc = (char*)pcExpression;
    int iLength = 0;
    while (*pc) {
        switch (*pc) {
        case '-':
            pc++;
            iLength += 8;
            break;
        case 'S':
        case 'L':
        case 'F':
        case 'R':
        case 'O':
        case 'T':
        case 'A':
        case 'B':
        case 'D':
        case 'M':
        case 'G':
            if (bCompiled && pc[1] < 0x20) {
                iLength += pc[1] + 2;
                pc += pc[1] + 2;
            } else {
                iLength++;
                pc++;
            }
            break;
        case 'C':
            if (bCompiled && pc[1] < 0x40) {
                iLength += pc[1] + 2;
                pc += pc[1] + 2;
            } else {
                iLength++;
                pc++;
            }
            break;
        case 's':
        case 'l':
        case 'f':
            if (bCompiled && pc[1] != '"' && pc[2] < 0x20) {
                iLength += 3;
                pc += 3;
            } else {
                iLength++;
                pc++;
            }
            break;
        case 'X':
            if (bCompiled && IsFunctionOpcode(*(short*)(pc + 1))) {
                iLength += 3;
                pc += 3;
            } else {
                iLength++;
                pc++;
            }
            break;
        default:
            iLength++;
            pc++;
            break;
        }
    }
    if (iLength) {
        char* pcInfix = m_acInfix;
        if (pcInfix) {
            char* pcPostfix = m_acPostfix;
            if (!pcPostfix) {
                SET_ERROR(EXPRESSION_OUT_OF_MEMORY)
                return 0;
            }

            // First pass: puts the formula in parentheses, cuts the binary tokens down to
            // their pointers, and makes a minus sign a "#" where it does not subtract.
            pc = m_acInfix;
            char cLast = '(';
            *pc = cLast;
            pc++;
            const char* pcFrom = pcExpression;
            while (*pcFrom) {
                if (bCompiled &&
                    (*pcFrom == 'S' || *pcFrom == 'L' || *pcFrom == 'F' || *pcFrom == 'R' || *pcFrom == 'O' || *pcFrom == 'T' ||
                     *pcFrom == 'A' || *pcFrom == 'B' || *pcFrom == 'D' || *pcFrom == 'M') && pcFrom[1] < 0x20) {
                    int iTokenSize = pcFrom[1] + 2;
                    memcpy(pc, pcFrom, 6);
                    pc[1] = 4;
                    pc += 6;
                    pcFrom += iTokenSize;
                } else if (bCompiled && *pcFrom == 'C' && pcFrom[1] < 0x40) {
                    int iTokenSize = pcFrom[1] + 2;
                    memcpy(pc, pcFrom, 6);
                    pc[1] = 4;
                    pc += 6;
                    pcFrom += iTokenSize;
                } else if (*pcFrom == '-' && (cLast == '(' || GetPrecedence(cLast) > 0)) {
                    if (cLast == '(') {
                        strcpy(pc, " # * ");
                        pc += 5;
                        cLast = '*';
                    } else {
                        cLast = '#';
                        *pc++ = cLast;
                    }
                    pcFrom++;
                } else if (bCompiled && *pcFrom == 'X' && IsFunctionOpcode(*(short*)(pcFrom + 1))) {
                    *pc++ = *pcFrom++;
                    *pc++ = *pcFrom++;
                    *pc++ = *pcFrom++;
                } else if (bCompiled && (*pcFrom == 's' || *pcFrom == 'l' || *pcFrom == 'f') && pcFrom[1] != '"' && pcFrom[2] < 0x20) {
                    *pc++ = *pcFrom++;
                    *pc++ = *pcFrom++;
                    *pc++ = *pcFrom++;
                } else {
                    if (*pcFrom > ' ') cLast = *pcFrom;
                    *pc++ = *pcFrom++;
                }
            }
            strcpy(pc, " )");

            // Second pass: "#( ... )" becomes "( # * ( ... ))".
            for (int i = 0; m_acInfix[i]; i++) {
                if (bCompiled &&
                    (m_acInfix[i] == 'S' || m_acInfix[i] == 'L' || m_acInfix[i] == 'F' || m_acInfix[i] == 'R' || m_acInfix[i] == 'O' || m_acInfix[i] == 'T' ||
                     m_acInfix[i] == 'A' || m_acInfix[i] == 'B' || m_acInfix[i] == 'D' || m_acInfix[i] == 'C' || m_acInfix[i] == 'M') && m_acInfix[i + 1] == 4) {
                    i += 5;
                } else if (bCompiled && m_acInfix[i] == 'X' && IsFunctionOpcode(*(short*)(m_acInfix + i + 1))) {
                    i += 2;
                } else if (bCompiled && (m_acInfix[i] == 's' || m_acInfix[i] == 'l' || m_acInfix[i] == 'f') && m_acInfix[i + 1] != '"' && m_acInfix[i + 2] < 0x20) {
                    i += 2;
                } else if (m_acInfix[i] == '#') {
                    int j = i + 1;
                    while (m_acInfix[j] && m_acInfix[j] < 0x21) j++;
                    if (m_acInfix[j] == '(') {
                        strcpy(pcPostfix, m_acInfix + j);
                        strcpy(m_acInfix + i, "( # * ");
                        i += 5;
                        char* pcRest = pcPostfix;
                        j = i + 1;
                        int iDepth = 0;
                        do {
                            if (*pcRest == '(') iDepth++;
                            else if (*pcRest == ')') iDepth--;
                            m_acInfix[j++] = *pcRest++;
                        } while (iDepth && *pcRest);
                        m_acInfix[j] = ')';
                        strcpy(m_acInfix + j + 1, pcRest);
                    }
                }
            }

            // Third pass: the operators wait on the stack for what they work on.
            pc = m_acInfix;
            char* pcTo = m_acPostfix;
            *pcTo = 0;
            while (*pc) {
                char acToken[MAX_TOKEN];
                ReadToken((const char**)&pc, acToken, bCompiled);
                if (strlen(acToken)) {
                    switch (acToken[0]) {
                    case '(':
                        if (m_kOperators.IsFull()) {
                            SET_ERROR(EXPRESSION_STACK_OVERFLOW)
                            return 0;
                        }
                        m_kOperators.Push(acToken[0]);
                        break;
                    case ')': {
                        if (m_kOperators.IsEmpty()) {
                            SET_ERROR(EXPRESSION_SYNTAX)
                            return 0;
                        }
                        char cOperator;
                        while ((cOperator = m_kOperators.Pop()) != '(') {
                            *pcTo++ = ' ';
                            *pcTo++ = cOperator;
                        }
                        break;
                    }
                    case '-':
                        if (strlen(acToken) > 1) goto number;
                    case '*':
                    case '+':
                    case '/':
                        while (!m_kOperators.IsEmpty()) {
                            char cOperator = m_kOperators.Pop();
                            if (GetPrecedence(cOperator) >= GetPrecedence(acToken[0])) {
                                *pcTo++ = ' ';
                                *pcTo++ = cOperator;
                            } else {
                                m_kOperators.Push(cOperator);
                                break;
                            }
                        }
                        if (m_kOperators.IsFull()) {
                            SET_ERROR(EXPRESSION_STACK_OVERFLOW)
                            return 0;
                        }
                        m_kOperators.Push(acToken[0]);
                        break;
                    case 'S':
                    case 'L':
                    case 'F':
                    case 'R':
                    case 'O':
                    case 'T':
                    case 'A':
                    case 'B':
                    case 'C':
                    case 'D':
                    case 'M':
                    case 'G':
                        if (!bCompiled || acToken[1] != 4) goto number;
                        *pcTo++ = ' ';
                        memcpy(pcTo, acToken, 6);
                        pcTo += 6;
                        break;
                    case 's':
                    case 'l':
                    case 'f':
                        if (!bCompiled || acToken[1] == '"' || acToken[2] >= 0x20) goto number;
                        memcpy(pcTo, acToken, 3);
                        pcTo += 3;
                        break;
                    case '#':
                        if (strlen(acToken) != 1) goto number;
                        strcpy(pcTo, " -1");
                        pcTo += 3;
                        break;
                    default:
                    number:
                        if (acToken[0] != '.') *pcTo++ = ' ';
                        strcpy(pcTo, acToken);
                        if (*pcTo == '#') *pcTo = '-';
                        pcTo += strlen(acToken);
                        break;
                    }
                }
            }
            *pcTo = 0;
            if (!m_kOperators.IsEmpty()) {
                SET_ERROR(EXPRESSION_SYNTAX)
                return 0;
            }
            return pcPostfix;
        } else {
            SET_ERROR(EXPRESSION_OUT_OF_MEMORY)
            return 0;
        }
    } else {
        SET_ERROR(EXPRESSION_SYNTAX)
        return 0;
    }
}

void InfixToPostfix::ReadToken(const char** ppcText, char* pcToken, bool bCompiled) {   // 0x00478e90
    const char* pc = *ppcText;
    char* pcTo = pcToken;
    bool bFirst = true;
    while (*pc && *pc < 0x21) pc++;
    while (*pc) {
        char c = *pc;
        if (bCompiled) {
            if (*pc == 'X' && IsFunctionOpcode(*(short*)(pc + 1))) {
                memcpy(pcTo, pc, 3);
                pcTo += 3;
                pc += 3;
                continue;
            }
            if ((c == 's' || c == 'l' || c == 'f') && pc[1] != '"' && pc[2] < 0x20) {
                memcpy(pcTo, pc, 3);
                pcTo += 3;
                pc += 3;
                continue;
            }
            if ((c == 'S' || c == 'L' || c == 'F' || c == 'R' || c == 'O' || c == 'T' || c == 'A' || c == 'B' ||
                 c == 'D' || c == 'M' || c == 'G') && pc[1] < 0x20) {
                memcpy(pcTo, pc, pc[1] + 2);
                pcTo[1] = 4;
                pcTo += 6;
                pc += pc[1] + 2;
                continue;
            }
            if (c == 'C' && pc[1] < 0x40) {
                memcpy(pcTo, pc, pc[1] + 2);
                pcTo += 6;
                pc += pc[1] + 2;
                continue;
            }
        }
        if (c == '"') {
            *pcTo++ = '"';
            pc++;
            while (*pc && *pc != '"') *pcTo++ = *pc++;
            if (*pc == '"') {
                *pcTo++ = '"';
                pc++;
            }
            break;
        }
        if (c == ' ' || c == '*' || c == '/' || c == '+' || (c == '-' && !bFirst) || c == '(' || c == ')') {
            if (bFirst) {
                *pcTo++ = c;
                pc++;
            }
            break;
        }
        *pcTo++ = c;
        bFirst = false;
        pc++;
    }
    *pcTo = 0;
    *ppcText = pc;
}

// Overwrites a pointer in a token that has been used.
#define CLEAR_POINTER(pcToken) \
    pcToken[2] = '@'; \
    pcToken[3] = '@'; \
    pcToken[4] = '@'; \
    pcToken[5] = '@';

// Reads the object that is a function's parameter.
#define READ_OBJECT_PARAMETER(cType) \
    ReadToken(&pc, pcToken, true); \
    if (*pcToken == cType) { \
        iParameter = *(int*)(pcToken + 2); \
        CLEAR_POINTER(pcToken) \
    } else { \
        SET_ERROR(EXPRESSION_BAD_OBJECT_POINTER) \
    }

// After a global variable pcToken stays two bytes further on, so each one leaves less room
// in acToken for the tokens behind it. A parameter of the wrong type is an error, but the
// evaluation goes on; the function is then not called and the last value is used again.
double InfixToPostfix::Evaluate(const char* pcExpression, Script* pScript, int iLength) {   // 0x004790e0
    int iSize = 0;
    char cParameter = 0;
    int iParameter = 0;
    ExpressionValue kResult;
    memset(&kResult, 0, sizeof(kResult));
    if (iLength) {
        iSize = iLength;
    } else {
        while (pcExpression[iSize]) {
            switch (pcExpression[iSize]) {
            case 'S':
            case 'L':
            case 'F':
            case 'R':
            case 'O':
            case 'T':
            case 'A':
            case 'B':
            case 'C':
            case 'D':
            case 'M':
            case 'G':
                iSize += 6;
                break;
            case 'X':
                if (IsFunctionOpcode(*(short*)(pcExpression + iSize + 1))) iSize += 3;
                else iSize++;
                break;
            case 's':
            case 'l':
            case 'f':
                iSize += 3;
                break;
            default:
                iSize++;
                break;
            }
        }
    }
    if (!iSize) return 0.0;
    if (m_iError) return 0.0;
    char acText[MAX_TEXT + 1];
    m_kValues.m_iTop = -1;
    if (!acText) {
        SET_ERROR(EXPRESSION_OUT_OF_MEMORY)
        return 0.0;
    }
    memcpy(acText, pcExpression, iSize);
    acText[iSize] = 0;

    char acToken[MAX_TOKEN];
    const char* pc = acText;
    char* pcToken = acToken;
    ReadToken(&pc, pcToken, true);
    if (!*pcToken) pcToken = 0;
    while (pcToken) {
        bool bPush = true;
        switch (*pcToken) {
        case '*':
            if (!m_kValues.IsEmpty()) {
                ExpressionValue kRight = m_kValues.Pop();
                if (!m_kValues.IsEmpty()) {
                    ExpressionValue kLeft = m_kValues.Pop();
                    if (!kLeft.m_bFloat) {
                        if (!kRight.m_bFloat) {
                            kResult.m_bFloat = false;
                            kResult.m_iValue = kRight.m_iValue * kLeft.m_iValue;
                        } else {
                            kResult.m_bFloat = true;
                            kResult.m_dValue = kRight.m_dValue * kLeft.m_iValue;
                        }
                    } else {
                        if (!kRight.m_bFloat) {
                            kResult.m_bFloat = true;
                            kResult.m_dValue = kRight.m_iValue * kLeft.m_dValue;
                        } else {
                            kResult.m_bFloat = true;
                            kResult.m_dValue = kRight.m_dValue * kLeft.m_dValue;
                        }
                    }
                    m_kValues.Push(kResult);
                } else {
                    SET_ERROR(EXPRESSION_STACK_UNDERFLOW)
                    return 0.0;
                }
            } else {
                SET_ERROR(EXPRESSION_STACK_UNDERFLOW)
                return 0.0;
            }
            break;
        case '/':
            if (!m_kValues.IsEmpty()) {
                ExpressionValue kRight = m_kValues.Pop();
                if (!m_kValues.IsEmpty()) {
                    ExpressionValue kLeft = m_kValues.Pop();
                    if (!kLeft.m_bFloat) {
                        if (!kRight.m_bFloat) {
                            if (kRight.m_iValue == 0) {
                                SET_ERROR(EXPRESSION_DIVIDE_BY_ZERO)
                                return 0.0;
                            }
                            kResult.m_bFloat = false;
                            kResult.m_iValue = kLeft.m_iValue / kRight.m_iValue;
                        } else {
                            if (kRight.m_dValue == 0.0) {
                                SET_ERROR(EXPRESSION_DIVIDE_BY_ZERO)
                                return 0.0;
                            }
                            kResult.m_bFloat = true;
                            kResult.m_dValue = kLeft.m_iValue / kRight.m_dValue;
                        }
                    } else {
                        if (!kRight.m_bFloat) {
                            if (kRight.m_iValue == 0) {
                                SET_ERROR(EXPRESSION_DIVIDE_BY_ZERO)
                                return 0.0;
                            }
                            kResult.m_bFloat = true;
                            kResult.m_dValue = kLeft.m_dValue / kRight.m_iValue;
                        } else {
                            if (kRight.m_dValue == 0.0) {
                                SET_ERROR(EXPRESSION_DIVIDE_BY_ZERO)
                                return 0.0;
                            }
                            kResult.m_bFloat = true;
                            kResult.m_dValue = kLeft.m_dValue / kRight.m_dValue;
                        }
                    }
                    m_kValues.Push(kResult);
                } else {
                    SET_ERROR(EXPRESSION_STACK_UNDERFLOW)
                    return 0.0;
                }
            } else {
                SET_ERROR(EXPRESSION_STACK_UNDERFLOW)
                return 0.0;
            }
            break;
        case '+':
            if (!m_kValues.IsEmpty()) {
                ExpressionValue kRight = m_kValues.Pop();
                if (!m_kValues.IsEmpty()) {
                    ExpressionValue kLeft = m_kValues.Pop();
                    if (!kLeft.m_bFloat) {
                        if (!kRight.m_bFloat) {
                            kResult.m_bFloat = false;
                            kResult.m_iValue = kRight.m_iValue + kLeft.m_iValue;
                        } else {
                            kResult.m_bFloat = true;
                            kResult.m_dValue = kRight.m_dValue + kLeft.m_iValue;
                        }
                    } else {
                        if (!kRight.m_bFloat) {
                            kResult.m_bFloat = true;
                            kResult.m_dValue = kRight.m_iValue + kLeft.m_dValue;
                        } else {
                            kResult.m_bFloat = true;
                            kResult.m_dValue = kRight.m_dValue + kLeft.m_dValue;
                        }
                    }
                    m_kValues.Push(kResult);
                } else {
                    SET_ERROR(EXPRESSION_STACK_UNDERFLOW)
                    return 0.0;
                }
            } else {
                SET_ERROR(EXPRESSION_STACK_UNDERFLOW)
                return 0.0;
            }
            break;
        case '-':
            if (strlen(pcToken) == 1) {
                if (!m_kValues.IsEmpty()) {
                    ExpressionValue kRight = m_kValues.Pop();
                    if (!m_kValues.IsEmpty()) {
                        ExpressionValue kLeft = m_kValues.Pop();
                        if (!kLeft.m_bFloat) {
                            if (!kRight.m_bFloat) {
                                kResult.m_bFloat = false;
                                kResult.m_iValue = kLeft.m_iValue - kRight.m_iValue;
                            } else {
                                kResult.m_bFloat = true;
                                kResult.m_dValue = kLeft.m_iValue - kRight.m_dValue;
                            }
                        } else {
                            if (!kRight.m_bFloat) {
                                kResult.m_bFloat = true;
                                kResult.m_dValue = kLeft.m_dValue - kRight.m_iValue;
                            } else {
                                kResult.m_bFloat = true;
                                kResult.m_dValue = kLeft.m_dValue - kRight.m_dValue;
                            }
                        }
                    } else if (!kRight.m_bFloat) {
                        kResult.m_bFloat = false;
                        kResult.m_iValue = -kRight.m_iValue;
                    } else {
                        kResult.m_bFloat = true;
                        kResult.m_dValue = -kRight.m_dValue;
                    }
                    m_kValues.Push(kResult);
                } else {
                    SET_ERROR(EXPRESSION_STACK_UNDERFLOW)
                    return 0.0;
                }
                break;
            }
            // A negative number: goes on with the default case.
        default:
            if (IsIntegerString(pcToken)) {
                kResult.m_bFloat = false;
                kResult.m_iValue = atol(pcToken);
            } else if (IsFloatString(pcToken)) {
                kResult.m_bFloat = true;
                kResult.m_dValue = atof(pcToken);
            } else {
                switch (*pcToken) {
                case 's':
                    kResult.m_bFloat = false;
                    kResult.m_iValue = pScript->GetShortValue(*(short*)(pcToken + 1) - 1, true);
                    break;
                case 'l':
                    kResult.m_bFloat = false;
                    kResult.m_iValue = pScript->GetLongValue(*(short*)(pcToken + 1) - 1, true);
                    break;
                case 'f':
                    kResult.m_bFloat = true;
                    kResult.m_dValue = pScript->GetFloatValue(*(short*)(pcToken + 1) - 1, true);
                    break;
                case 'S':
                    kResult.m_bFloat = false;
                    kResult.m_iValue = (int)(*(GlobalVariable**)(pcToken + 2))->m_fValue;
                    CLEAR_POINTER(pcToken)
                    pcToken += 2;
                    break;
                case 'L':
                    kResult.m_bFloat = false;
                    kResult.m_iValue = (int)(*(GlobalVariable**)(pcToken + 2))->m_fValue;
                    CLEAR_POINTER(pcToken)
                    pcToken += 2;
                    break;
                case 'F':
                    kResult.m_bFloat = true;
                    kResult.m_dValue = (*(GlobalVariable**)(pcToken + 2))->m_fValue;
                    CLEAR_POINTER(pcToken)
                    pcToken += 2;
                    break;
                case 'M': {
                    char cNameLength = pcToken[1];
                    Script* pOther = *(Script**)(pcToken + 2);
                    switch (pcToken[cNameLength + 2]) {
                    case 's':
                        kResult.m_bFloat = false;
                        kResult.m_iValue = pOther->GetShortValue(*(short*)(pcToken + cNameLength + 3) - 1, true);
                        break;
                    case 'l':
                        kResult.m_bFloat = false;
                        kResult.m_iValue = pOther->GetLongValue(*(short*)(pcToken + cNameLength + 3) - 1, true);
                        break;
                    case 'f':
                        kResult.m_bFloat = true;
                        kResult.m_dValue = pOther->GetFloatValue(*(short*)(pcToken + cNameLength + 3) - 1, true);
                        break;
                    }
                    break;
                }
                case 'R': {
                    Reference* pReference = *(Reference**)(pcToken + 2);
                    char cNameLength = pcToken[1];
                    if (pReference->GetScriptVariables()) {
                        switch (pcToken[cNameLength + 2]) {
                        case 's':
                            kResult.m_bFloat = false;
                            kResult.m_iValue = pReference->GetScriptVariables()->m_psShortValues[pcToken[cNameLength + 3] - 1];
                            break;
                        case 'l':
                            kResult.m_bFloat = false;
                            kResult.m_iValue = pReference->GetScriptVariables()->m_plLongValues[pcToken[cNameLength + 3] - 1];
                            break;
                        case 'f':
                            kResult.m_bFloat = true;
                            kResult.m_dValue = pReference->GetScriptVariables()->m_pfFloatValues[pcToken[cNameLength + 3] - 1];
                            break;
                        }
                    }
                    break;
                }
                case 'O':
                    pcToken[1] = '@';
                    CLEAR_POINTER(pcToken)
                    bPush = false;
                    break;
                case 'X': {
                    int iOpcode = *(short*)(pcToken + 1);
                    switch (iOpcode) {
                    case SCRIPT_OP_SCRIPT_RUNNING:
                        READ_OBJECT_PARAMETER('M')
                        break;
                    case SCRIPT_OP_GET_POS:
                    case SCRIPT_OP_GET_ANGLE:
                    case SCRIPT_OP_GET_STARTING_POS:
                    case SCRIPT_OP_GET_STARTING_ANGLE:
                        cParameter = pcToken[3];
                        break;
                    case SCRIPT_OP_RANDOM:
                        iParameter = *(short*)(pcToken + 3);
                        break;
                    case SCRIPT_OP_GET_JOURNAL_INDEX:
                        READ_OBJECT_PARAMETER('D')
                        break;
                    case SCRIPT_OP_PC_EXPELLED:
                    case SCRIPT_OP_GET_PC_RANK:
                        READ_OBJECT_PARAMETER('T')
                        break;
                    case SCRIPT_OP_GET_DISTANCE:
                    case SCRIPT_OP_AI_ACTIVATE:
                    case SCRIPT_OP_GET_LINE_OF_SIGHT:
                    case SCRIPT_OP_GET_DETECTED:
                    case SCRIPT_OP_GET_TARGET:
                        READ_OBJECT_PARAMETER('R')
                        break;
                    case SCRIPT_OP_GET_ARMOR_TYPE:
                        iParameter = *(short*)(pcToken + 3);
                        break;
                    case SCRIPT_OP_GET_SQUARE_ROOT: {
                        float fNumber = -1.0f;
                        ReadToken(&pc, pcToken, true);
                        switch (*pcToken) {
                        case 's':
                            fNumber = (float)pScript->GetShortValue(*(short*)(pcToken + 1) - 1, true);
                            break;
                        case 'l':
                            fNumber = (float)pScript->GetLongValue(*(short*)(pcToken + 1) - 1, true);
                            break;
                        case 'f':
                            fNumber = pScript->GetFloatValue(*(short*)(pcToken + 1) - 1, true);
                            break;
                        }
                        if (fNumber >= 0.0f) {
                            iParameter = *(int*)&fNumber;
                        } else {
                            SET_ERROR(EXPRESSION_SYNTAX)
                        }
                        break;
                    }
                    case SCRIPT_OP_HAS_SOUL_GEM:
                    case SCRIPT_OP_GET_ITEM_COUNT:
                    case SCRIPT_OP_GET_DEAD_COUNT:
                    case SCRIPT_OP_REPAIRED_ON_ME:
                    case SCRIPT_OP_HIT_ON_ME:
                    case SCRIPT_OP_HIT_ATTEMPT_ON_ME:
                    case SCRIPT_OP_ADD_SPELL:
                    case SCRIPT_OP_REMOVE_SPELL:
                    case SCRIPT_OP_GET_SPELL:
                    case SCRIPT_OP_REMOVE_SPELL_EFFECTS:
                    case SCRIPT_OP_GET_SPELL_EFFECTS:
                    case SCRIPT_OP_HAS_ITEM_EQUIPPED:
                        READ_OBJECT_PARAMETER('O')
                        break;
                    case SCRIPT_OP_GET_RACE:
                        READ_OBJECT_PARAMETER('A')
                        break;
                    case SCRIPT_OP_GET_PC_CELL:
                        READ_OBJECT_PARAMETER('C')
                        break;
                    case SCRIPT_OP_GET_SOUND_PLAYING:
                        READ_OBJECT_PARAMETER('B')
                        break;
                    case SCRIPT_OP_GET_EFFECT:
                        iParameter = *(short*)(pcToken + 3);
                        break;
                    case SCRIPT_OP_JOURNAL:
                        ReportWarning("Don't use Journal in an if statement.");
                        SET_ERROR(EXPRESSION_SYNTAX)
                        return 0.0;
                    }
                    if (!m_iError) {
                        kResult.m_bFloat = true;
                        kResult.m_dValue = pScript->executeScriptOpCode(iOpcode, cParameter, (BaseObject*)iParameter);
                    }
                    break;
                }
                default:
                    SET_ERROR(EXPRESSION_SYNTAX)
                    return 0.0;
                }
            }
            if (bPush) m_kValues.Push(kResult);
            break;
        }
        if (pcToken) {
            ReadToken(&pc, pcToken, true);
            if (!*pcToken) pcToken = 0;
        }
    }

    if (!m_kValues.IsEmpty()) {
        ExpressionValue kValue = m_kValues.Pop();
        if (m_kValues.IsEmpty()) {
            if (!kValue.m_bFloat) return kValue.m_iValue;
            return kValue.m_dValue;
        }
        SET_ERROR(EXPRESSION_SYNTAX)
    } else {
        SET_ERROR(EXPRESSION_SYNTAX)
    }
    return 0.0;
}
