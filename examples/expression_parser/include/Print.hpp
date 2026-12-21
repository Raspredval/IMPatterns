#pragma once
#include <Patterns.hpp>
#include <print>

#include "Token.hpp"
#include "LineTracker.hpp"

template<typename... Args>
inline void
Print(int iLevel, const std::format_string<const Args&...>& strfmt, const Args&... args) {
    for (int i = 0; i < iLevel; ++i) {
        std::print("  ");
    } std::print(strfmt, args...);
}

inline void
PrintTokens(imp::MemStream<char8_t>& stream, imp::CaptureView<Token> tokens, const LineTracker& l, int iLevel = 0) {
    std::span<const char8_t>
        spnStreamData   = stream.StreamData();
    for (const auto& tkn : tokens) {
        imp::StringView<char8_t>
            strvTokenU8 = tkn.match.GetStringView(stream);
        std::string_view
            strvToken   = { (const char*)strvTokenU8.data(), strvTokenU8.size() };
        SrcPos
            posToken    = l.GetSrcPos(spnStreamData, tkn.match.Begin());

        Print(iLevel, "ln {} col {}: ",
            posToken.iLn, posToken.iCol);

        TokenType
            iTknID  = (TokenType)tkn.tag.iType;
        switch (iTknID) {
        break; case TOKTYPE_EXPR: {
            ExprType
                iExprID = (ExprType)tkn.tag.iSubType;
            switch (iExprID) {
            break; case EXPRTYPE_FULL:
                std::print("expression: [[ {} ]] {{\n", strvToken);
                PrintTokens(stream, tkn.children, l, iLevel + 1);
                Print(iLevel, "}}\n\n");

            break; case EXPRTYPE_SUB:
                std::print("sub expression: [[ {} ]] {{\n", strvToken);
                PrintTokens(stream, tkn.children, l, iLevel + 1);
                Print(iLevel, "}}\n");

            break; case EXPRTYPE_ARG:
                std::print("argument: [[ {} ]] {{\n", strvToken);
                PrintTokens(stream, tkn.children, l, iLevel + 1);
                Print(iLevel, "}}\n");
            }
        }

        break; case TOKTYPE_COMMENT: {
            CommType
                iCommID = (CommType)tkn.tag.iSubType;
            switch (iCommID) {
            break; case COMMTYPE_ENDLINE:
                std::print("endline comment: [[ {} ]]\n", strvToken);

            break; case COMMTYPE_INLINE:
                std::print("inline comment: [[ {} ]]\n", strvToken);
            }
        }

        break; case TOKTYPE_VALUE: {
            ValType
                iValID  = (ValType)tkn.tag.iSubType;
            switch (iValID) {
            break; case VALTYPE_INT:
                std::print("integer: [[ {} ]]\n", strvToken);

            break; case VALTYPE_FLOAT:
                std::print("float: [[ {} ]]\n", strvToken);

            break; case VALTYPE_BOOL:
                std::print("boolean: [[ {} ]]\n", strvToken);

            break; case VALTYPE_STR:
                std::print("string: [[ {} ]]\n", strvToken);

            break; case VALTYPE_SUBNAME:
                std::print("subname: [[ {} ]]\n", strvToken);

            break; case VALTYPE_FULLNAME: {
                std::print("identifier: [[ {} ]]", strvToken);
                if (!tkn.children.empty()) {
                    std::print(" {{\n");
                    PrintTokens(stream, tkn.children, l, iLevel + 1);
                    Print(iLevel, "}}");
                } std::print("\n");
            }

            }
        }

        break; case TOKTYPE_TERNOP: {
            OpType
                iOpID   = (OpType)tkn.tag.iSubType;
            std::print("ternary op: [[ {} ]] (opID: 0x{:02X}, precedence: {}, {}) {{\n",
                strvToken,
                (int)iOpID,
                getOpPrecedence(iOpID),
                isLeftAssociable(iOpID)
                    ? "left associable"
                    : "right associable"
            );
            PrintTokens(stream, tkn.children, l, iLevel + 1);
            Print(iLevel, "}}\n");
        }

        break; case TOKTYPE_BINOP: {
            OpType
                iOpID   = (OpType)tkn.tag.iSubType;
            std::print("binary op: [[ {} ]] (opID: 0x{:02X}, precedence: {}, {})\n",
                strvToken,
                (int)iOpID,
                getOpPrecedence(iOpID),
                isLeftAssociable(iOpID)
                    ? "left associable"
                    : "right associable"
            );
        }

        break; case TOKTYPE_UNOP: {
            OpType
                iOpID   = (OpType)tkn.tag.iSubType;
            std::print("unary op: [[ {} ]] (opID: 0x{:02X}, precedence: {}, {})",
                strvToken,
                (int)iOpID,
                getOpPrecedence(iOpID),
                isLeftAssociable(iOpID)
                    ? "left associable"
                    : "right associable"
            );

            switch (iOpID) {
            case OPTYPE_CALL:
            case OPTYPE_INDEX:
            case OPTYPE_CAST:
                if (!tkn.children.empty()) {
                    std::print(" {{\n");
                    PrintTokens(stream, tkn.children, l, iLevel + 1);
                    Print(iLevel, "}}");
                }

            [[fallthrough]];
            default:
                std::print("\n");
            }
        }

        }
    }
}