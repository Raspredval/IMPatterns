#include <MappedFile.hpp>
#include <Patterns.hpp>

#include <cassert>
#include <string_view>

#include "Token.hpp"
#include "Print.hpp"
#include "LineTracker.hpp"
#include "TypeTracker.hpp"

struct State {
    LineTracker l;
    TypeTracker t;
};

#define IMP_CHARTYPE    char8_t
#define IMP_CAPTURETAG  Token
#define IMP_USERDATA    State&
using pt = IMP_PATTERNS();

namespace grammar {
    IMP_DECL_RULE(static eval);
    IMP_DECL_RULE(static endl_comment);
    IMP_DECL_RULE(static inln_comment);
    IMP_DECL_RULE(static cond_op);
    IMP_DECL_RULE(static bin_op);
    IMP_DECL_RULE(static pref_un_op);
    IMP_DECL_RULE(static post_un_op);
    IMP_DECL_RULE(static call_op);
    IMP_DECL_RULE(static index_op);
    IMP_DECL_RULE(static operand);
    IMP_DECL_RULE(static number);
    IMP_DECL_RULE(static boolean);
    IMP_DECL_RULE(static string);
    IMP_DECL_RULE(static named);
    IMP_DECL_RULE(static identifier);
    IMP_DECL_RULE(static sub_expr);
    IMP_DECL_RULE(static full_expr);
    IMP_DECL_RULE(static brkt_expr);
    IMP_DECL_RULE(static cast_op);
    IMP_DECL_RULE(static line_break);
    IMP_DECL_RULE(static spacing);
    IMP_DECL_RULE(static pipe_op);

    IMP_MAKE_RULE(endl_comment, (
        pt::Capt<{TOKTYPE_COMMENT, COMMTYPE_ENDLINE}>(
            pt::Str<U"//">() >> pt::Any(pt::NegSet<pt::LineBreak>())
        ) >> (pt::Fn<line_break>() | pt::NoChars())
    ))

    IMP_MAKE_RULE(spacing, (
        pt::Any(pt::Set<pt::Space>()) >> pt::Any(
            (pt::Fn<line_break>() | pt::Fn<inln_comment>() | pt::Fn<endl_comment>()) >> pt::Any(pt::Set<pt::Space>())
        )
    ))

    static constexpr auto
    CommentDelimiter    = imp::CharSet<U"*\n">{};

    IMP_MAKE_RULE(inln_comment, (
        pt::Capt<{TOKTYPE_COMMENT, COMMTYPE_INLINE}> (
            pt::Str<U"/*">() >> pt::Any(pt::NegSet<CommentDelimiter>()) >> pt::Any(
                (pt::Fn<line_break>() | pt::LookAhead(pt::Not(pt::Str<U"*/">())) >> pt::Str<U"*">()) >>
                pt::Any(pt::NegSet<CommentDelimiter>())
            ) >> pt::Str<U"*/">()
        )
    ))

    IMP_MAKE_RULE(full_expr, (
        pt::Fn<spacing>() >> pt::Opt(
            pt::CaptGr<{TOKTYPE_EXPR, EXPRTYPE_FULL}>(
                pt::Fn<sub_expr>()
            ) >> pt::Fn<spacing>()
        ) >> pt::Str<U";">() >> pt::Fn<spacing>()
    ))

    IMP_MAKE_HANDLER(static line_break_handler, {
        if (m) {
            usr_val.l.InsertLine(stream.GetPos());
        }

        return m;
    })

    IMP_MAKE_RULE(line_break, (
        pt::Set<pt::LineBreak>() / pt::Fn<line_break_handler>()
    ))

    IMP_MAKE_RULE(sub_expr,
        pt::Fn<operand>() >> pt::Any(
            pt::Fn<spacing>() >> (
                pt::Fn<pipe_op>() | pt::Fn<cond_op>() |
                pt::Fn<bin_op>() >> pt::Fn<spacing>() >> pt::Fn<operand>()
            )
        )
    )

    IMP_MAKE_RULE(pipe_op, (
        pt::CaptDict<
            { U"|>", { TOKTYPE_BINOP, OPTYPE_PIPEBK }},
            { U"|<", { TOKTYPE_BINOP, OPTYPE_PIPEFR }}
        >() >> pt::Fn<spacing>() >>
        (pt::Fn<brkt_expr>() | pt::Fn<identifier>()) >>
        pt::Fn<spacing>() >> pt::Fn<call_op>()
    ))

    IMP_MAKE_RULE(cond_op, (
        pt::CaptGr<{TOKTYPE_TERNOP, OPTYPE_CONDOP}>(
            pt::Str<U"?">() >> pt::Fn<spacing>() >>
            pt::CaptGr<{TOKTYPE_EXPR, EXPRTYPE_ARG}>(pt::Fn<sub_expr>()) >>
            pt::Fn<spacing>() >> pt::Str<U":">() >> pt::Fn<spacing>() >>
            pt::CaptGr<{TOKTYPE_EXPR, EXPRTYPE_ARG}>(pt::Fn<sub_expr>())
        )
    ))

    IMP_MAKE_RULE(operand,
        pt::Any(pt::Fn<pref_un_op>() >> pt::Fn<spacing>()) >> (
            pt::Fn<identifier>() |
            pt::Fn<number>()     |
            pt::Fn<boolean>()    |
            pt::Fn<string>()     |
            pt::Fn<brkt_expr>()
        ) >> pt::Any(pt::Fn<spacing>() >> pt::Fn<post_un_op>())
    )

    IMP_MAKE_RULE(number, (
        pt::Capt<{TOKTYPE_VALUE, VALTYPE_INT}>(
            pt::Some(pt::Set<pt::Digit>())
        ) >> pt::Opt(
            pt::CaptMerge<{TOKTYPE_VALUE, VALTYPE_FLOAT}>(
                pt::Str<U".">() >> pt::Some(pt::Set<pt::Digit>())
            )
        )
    ))

    IMP_MAKE_RULE(boolean, (
        pt::Capt<{TOKTYPE_VALUE, VALTYPE_BOOL}>(
            pt::Dict<U"true", U"false">()
        )
    ))

    static constexpr auto
    Underscore      = imp::CharSet<U"_">{};

    static constexpr auto
    AlphaRussian    = imp::CharSet<U"АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ">() +
                        imp::CharSet<U"абвгдеёжзийклмнопрстуфхцчшщъыьэюя">();

    static constexpr auto
    AlphaGreek      = imp::CharSet<U"ΑΒΓΔΕΖΗΘΙΚΛΜΝΞΟΠΡΣΤΥΦΧΨΩ">() +
                        imp::CharSet<U"αβγδεζηθικλμνξοπρστυφχψω">();

    static constexpr auto
    AlphaLatin      = imp::CharSet<U"ABCDEFGHIJKLMNOPQRSTUVWXYZ">() +
                        imp::CharSet<U"abcdefghijklmnopqrstuvwxyz">();

    static constexpr auto
    Alpha           = AlphaLatin + AlphaGreek + AlphaRussian;

    static constexpr auto
    Alnum           = Alpha + pt::Digit;

    IMP_MAKE_RULE(named, (
        pt::NegDict<U"if", U"else">( // add more keywords later
            pt::Set<Alpha + Underscore>() >> pt::Any(pt::Set<Alnum + Underscore>())
        )
    ))

    IMP_MAKE_RULE(identifier, (
        pt::CaptGr<{TOKTYPE_VALUE, VALTYPE_FULLNAME}>(
            pt::Capt<{TOKTYPE_VALUE, VALTYPE_SUBNAME}>(pt::Fn<named>()) >>
            pt::Any(
                pt::Fn<spacing>() >> pt::Str<U".">() >>
                pt::Fn<spacing>() >> pt::Capt<{TOKTYPE_VALUE, VALTYPE_SUBNAME}>(pt::Fn<named>())
            )
        )
    ))

    static constexpr auto
    StrDelimiter    = imp::CharSet<U"\"\n">{};

    IMP_MAKE_RULE(string, (
        pt::Capt<{TOKTYPE_VALUE, VALTYPE_STR}>(
            pt::Str<U"\"">() >>
            pt::Any(pt::NegSet<StrDelimiter>()) >>
            pt::Str<U"\"">()
        )
    ))

    IMP_MAKE_RULE(brkt_expr, (
        pt::Str<U"(">() >> pt::Fn<spacing>() >>
        pt::CaptGr<{TOKTYPE_EXPR, EXPRTYPE_SUB}>(pt::Fn<sub_expr>()) >>
        pt::Fn<spacing>() >> pt::Str<U")">()
    ))

    IMP_MAKE_RULE(bin_op, (
        pt::CaptDict<
            { U"^^",  { TOKTYPE_BINOP, OPTYPE_POW      }},
            { U"*",   { TOKTYPE_BINOP, OPTYPE_MUL      }},
            { U"/",   { TOKTYPE_BINOP, OPTYPE_DIV      }},
            { U"%",   { TOKTYPE_BINOP, OPTYPE_MOD      }},
            { U"+",   { TOKTYPE_BINOP, OPTYPE_ADD      }},
            { U"-",   { TOKTYPE_BINOP, OPTYPE_SUB      }},
            { U"<",   { TOKTYPE_BINOP, OPTYPE_LESS     }},
            { U"<=",  { TOKTYPE_BINOP, OPTYPE_LESSEQ   }},
            { U">",   { TOKTYPE_BINOP, OPTYPE_GREAT    }},
            { U">=",  { TOKTYPE_BINOP, OPTYPE_GREATEQ  }},
            { U"==",  { TOKTYPE_BINOP, OPTYPE_EQUAL    }},
            { U"!=",  { TOKTYPE_BINOP, OPTYPE_NOTEQUAL }},
            { U"&&",  { TOKTYPE_BINOP, OPTYPE_BOOLAND  }},
            { U"||",  { TOKTYPE_BINOP, OPTYPE_BOOLOR   }},
            { U"=",   { TOKTYPE_BINOP, OPTYPE_ASSIGN   }},
            { U"+=",  { TOKTYPE_BINOP, OPTYPE_ADDASS   }},
            { U"-=",  { TOKTYPE_BINOP, OPTYPE_SUBASS   }},
            { U"*=",  { TOKTYPE_BINOP, OPTYPE_MULASS   }},
            { U"/=",  { TOKTYPE_BINOP, OPTYPE_DIVASS   }},
            { U"%=",  { TOKTYPE_BINOP, OPTYPE_MODASS   }},
            { U"^^=", { TOKTYPE_BINOP, OPTYPE_POWASS   }}
        >()
    ))

    IMP_MAKE_RULE(pref_un_op, (
        pt::CaptDict<
            { U"++", { TOKTYPE_UNOP, OPTYPE_PREFINC  }},
            { U"--", { TOKTYPE_UNOP, OPTYPE_PREFDEC  }},
            { U"+",  { TOKTYPE_UNOP, OPTYPE_PLUS     }},
            { U"-",  { TOKTYPE_UNOP, OPTYPE_MINUS    }},
            { U"!",  { TOKTYPE_UNOP, OPTYPE_NOT      }},
            { U"*",  { TOKTYPE_UNOP, OPTYPE_DEREF    }},
            { U"&",  { TOKTYPE_UNOP, OPTYPE_ADDROF   }}
        >() | pt::Fn<cast_op>()
    ))

    IMP_MAKE_HANDLER(typecheck_handler, {
        if (m) {
            imp::StringView<char8_t>
                strvTypename    = m.GetStringView(stream);
            if (!usr_val.t.HasType(strvTypename))
                m.Toggle();
        }

        return m;
    })

    IMP_MAKE_RULE(cast_op, (
        pt::Str<U"(">() >> pt::Fn<spacing>() >>
        pt::CaptGr<{TOKTYPE_UNOP, OPTYPE_CAST}>(
            pt::Fn<identifier>(), pt::Fn<typecheck_handler>()
        ) >> pt::Fn<spacing>() >> pt::Str<U")">()
    ))

    IMP_MAKE_RULE(post_un_op, (
        pt::CaptDict<
            { U"++", { TOKTYPE_UNOP, OPTYPE_POSTINC  }},
            { U"--", { TOKTYPE_UNOP, OPTYPE_POSTDEC  }}
        >() | pt::Fn<call_op>() | pt::Fn<index_op>()
    ))

    IMP_MAKE_RULE(call_op, (
        pt::CaptGr<{TOKTYPE_UNOP, OPTYPE_CALL}>(
            pt::Str<U"(">() >> pt::Fn<spacing>() >>
            pt::Opt(
                pt::CaptGr<{TOKTYPE_EXPR, EXPRTYPE_ARG}>(pt::Fn<sub_expr>()) >>
                pt::Fn<spacing>() >> pt::Any(
                    pt::Str<U",">() >> pt::Fn<spacing>() >>
                    pt::CaptGr<{TOKTYPE_EXPR, EXPRTYPE_ARG}>(pt::Fn<sub_expr>()) >>
                    pt::Fn<spacing>()
                )
            ) >> pt::Str<U")">()
        )
    ))

    IMP_MAKE_RULE(index_op, (
        pt::CaptGr<{TOKTYPE_UNOP, OPTYPE_INDEX}>(
            pt::Str<U"[">() >> pt::Fn<spacing>() >>
            pt::CaptGr<{TOKTYPE_EXPR, EXPRTYPE_ARG}>(pt::Fn<sub_expr>()) >>
            pt::Fn<spacing>() >> pt::Any(
                pt::Str<U",">() >> pt::Fn<spacing>() >>
                pt::CaptGr<{TOKTYPE_EXPR, EXPRTYPE_ARG}>(pt::Fn<sub_expr>()) >>
                pt::Fn<spacing>()
            ) >> pt::Str<U"]">()
        )
    ))

    IMP_MAKE_RULE(eval,
        pt::NoChars() | pt::Fn<full_expr>() >> pt::Fn<eval>()
    )
}

int main() {
    std::string_view
        strvFilename    = "./assets/test.txt";

    try {
        imp::MappedFile
            mapped_file     = {strvFilename};
        std::span<const char8_t>
            file_view       = mapped_file.GetView<char8_t>();

        if (file_view.empty())
            throw std::runtime_error("empty file view");

        pt::Captures
            tokens  = {};
        pt::MemStream
            stream  = {file_view};
        State
            state   = {};

        if (!pt::Eval(pt::Fn<grammar::eval>(), stream, tokens, state)) {
            SrcPos
                src_pos = state.l.GetSrcPos(stream.StreamData(), stream.GetPos());
            std::print(stderr,
                "parser failed at: ln {} col {}\n",
                src_pos.iLn, src_pos.iCol
            );

            return EXIT_FAILURE;
        }

        PrintTokens(stream, tokens, state.l);
        return EXIT_SUCCESS;
    }
    catch (const std::exception& err) {
        std::print(stderr, "Error: {}\n",
            err.what());
        return EXIT_FAILURE;
    }
}