// The formulas of the scripts: "( health + 5 ) * 2". The compiler turns one into
// postfix ("health 5 + 2 *", Parse), and the running script works that out (Evaluate).
//
// Compiled formulas hold binary tokens beside the text. Each starts with a letter:
//   's' 'l' 'f'          a local variable: the letter and its index from 1 as a word
//   'S' 'L' 'F'          a global variable, by name; once resolved, a pointer
//   'R'                  a reference whose local variable follows
//   'M'                  a script whose local variable follows
//   'X'                  a script function: the opcode as a word, then its parameter
//   'A' 'B' 'C' 'D' 'G' 'O' 'T'   a function's parameter: an object, by name or pointer
// The capital letters are followed by the length of the name as a byte and the name.
// Resolving a name writes the object's pointer over it (Script::ResolveReferences).
#ifndef GAME_INFIX_TO_POSTFIX_H
#define GAME_INFIX_TO_POSTFIX_H

#include <mw/common.h>

class Script;

// InfixToPostfix::m_iError. The texts are in g_apcExpressionErrors.
enum ExpressionError {
    EXPRESSION_NO_ERROR = 0,
    EXPRESSION_OUT_OF_MEMORY = 1,
    EXPRESSION_STACK_OVERFLOW = 2,
    EXPRESSION_STACK_UNDERFLOW = 3,
    EXPRESSION_DIVIDE_BY_ZERO = 4,
    EXPRESSION_SYNTAX = 5,
    EXPRESSION_BAD_OBJECT_POINTER = 6
};

extern const char* g_apcExpressionErrors[];      // 0x00789abc

// A number in a formula: whole numbers stay whole until they meet a fraction.
struct ExpressionValue {
    bool m_bFloat;                               // +0x00
    union {                                      // +0x08
        int m_iValue;
        double m_dValue;
    };
};
MW_ASSERT_SIZE(ExpressionValue, 0x10);

template <class T, int SIZE> class ExpressionStack {
public:
    ExpressionStack() { m_iTop = -1; }
    bool IsEmpty() { return m_iTop == -1; }
    bool IsFull() { return m_iTop + 1 == SIZE; }
    void Push(T kItem) { m_aItems[++m_iTop] = kItem; }
    T Pop() { return m_aItems[m_iTop--]; }

    T m_aItems[SIZE];
    int m_iTop;                                  // -1 when it is empty
};

class InfixToPostfix {
public:
    enum { MAX_TEXT = 0x200, MAX_TOKEN = 0x40, MAX_OPERATORS = 0x40, MAX_VALUES = 0x20 };

    InfixToPostfix();                            // 0x00478600
    ~InfixToPostfix();                           // 0x006e9a00 (folded)
    // The formula in postfix, valid until the next call; 0 after an error.
    // bCompiled: it holds binary tokens.
    char* Parse(const char* pcExpression, bool bCompiled);   // 0x00478620
    // Copies the next number, name, operator or binary token to pcToken and moves
    // *ppcText behind it. Working name.
    void ReadToken(const char** ppcText, char* pcToken, bool bCompiled);   // 0x00478e90
    // The value of a compiled postfix formula, 0 after an error. iLength is 0 when
    // it is not known.
    double Evaluate(const char* pcExpression, Script* pScript, int iLength);   // 0x004790e0

    int m_iError;                                // +0x000: EXPRESSION_*
    char m_acInfix[MAX_TEXT];                    // +0x004
    char m_acPostfix[MAX_TEXT];                  // +0x204
    ExpressionStack<char, MAX_OPERATORS> m_kOperators;           // +0x404
    ExpressionStack<ExpressionValue, MAX_VALUES> m_kValues;      // +0x448
};
MW_ASSERT_OFFSET(InfixToPostfix, m_kOperators, 0x404);
MW_ASSERT_OFFSET(InfixToPostfix, m_kValues, 0x448);
MW_ASSERT_SIZE(InfixToPostfix, 0x650);

#endif // GAME_INFIX_TO_POSTFIX_H
