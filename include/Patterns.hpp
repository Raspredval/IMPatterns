#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <concepts>

#include "Match.hpp"
#include "Vector.hpp"
#include "CharSet.hpp"
#include "MemStream.hpp"
#include "Dictionary.hpp"
#include "FixedString.hpp"

#define IMP_DECL_RULE(NAME) imp::Match NAME (imp::MemStream<IMP_CHARTYPE>& s, imp::Captures<IMP_CAPTURETAG>& c, IMP_USERDATA d)
#define IMP_MAKE_RULE(NAME, FN) IMP_DECL_RULE(NAME) { return (FN)(s, c, d); }
#define IMP_DECL_HANDLER(NAME) imp::Match NAME ([[maybe_unused]] imp::MemStream<IMP_CHARTYPE>& stream, [[maybe_unused]] imp::Match m, [[maybe_unused]] imp::CaptureView<IMP_CAPTURETAG> captures, [[maybe_unused]] IMP_USERDATA usr_val)
#define IMP_MAKE_HANDLER(NAME, DEF) IMP_DECL_HANDLER(NAME) DEF
#define IMP_PATTERNS() imp::Patterns<IMP_CHARTYPE, IMP_CAPTURETAG, IMP_USERDATA>

namespace imp {
    template<typename CaptTag>
    struct Capture {
        Match
            match;
        CaptTag
            tag;
        Vector<Capture>
            children;
    };

    template<typename CaptTag>
    using Captures =
        Vector<Capture<CaptTag>>;

    template<typename CaptTag>
    using CaptureView =
        std::span<const Capture<CaptTag>>;

    template<typename Fn, typename CharT, typename CaptTag, typename UserData>
    concept Pattern =
        std::is_class_v<Fn> &&
        std::same_as<std::invoke_result_t<const Fn, MemStream<CharT>&, Captures<CaptTag>&, UserData>, Match>;

    template<typename Fn, typename CharT, typename CaptTag, typename UserData>
        concept Handler =
            std::is_class_v<Fn> &&
            std::same_as<std::invoke_result_t<const Fn, MemStream<CharT>&, Match, CaptureView<CaptTag>, UserData>, Match>;

    namespace __impl {
        template<typename CharT, typename CaptTag>
        inline void
        RestoreState(intptr_t iOldPos, size_t uCptCnt, MemStream<CharT>& stream, Captures<CaptTag>& captures) noexcept {
            stream.SetPos(iOldPos);
            while (captures.size() > uCptCnt)
                captures.pop_back();
        }

        template<typename CharT, size_t N, typename CaptTag>
        struct TaggedFixedString {
            consteval TaggedFixedString(const CharT (&szData)[N], const CaptTag& tag) :
                capt_str{szData}, capt_tag{tag} {}

            const imp::FixedString<CharT, N>
                capt_str;
            const CaptTag
                capt_tag;
        };
    }

    template<__impl::CharType CharT, typename CaptTag, typename UserData>
    struct Patterns {
        static constexpr const auto&
        Digit       = imp::Digit;

        static constexpr const auto&
        HexDigit    = imp::HexDigit;

        static constexpr const auto&
        OctDigit    = imp::OctDigit;

        static constexpr const auto&
        BinDigit    = imp::BinDigit;

        static constexpr const auto&
        Uppercase   = imp::Uppercase;

        static constexpr const auto&
        Lowercase   = imp::Lowercase;

        static constexpr const auto&
        Alpha       = imp::Alpha;

        static constexpr const auto&
        Alnum       = imp::Alnum;

        static constexpr const auto&
        Space       = imp::Space;

        static constexpr const auto&
        LineBreak   = imp::LineBreak;

        using Capture =
            imp::Capture<CaptTag>;
        using Captures =
            imp::Captures<CaptTag>;
        using CaptureView =
            imp::CaptureView<CaptTag>;

        using MemStream =
            imp::MemStream<CharT>;
        using MemStreamCharType =
            typename MemStream::char_type;

        template<size_t N>
        using FixedString =
            imp::FixedString<MemStreamCharType, N>;

        template<size_t N>
        using TaggedFixedString =
            __impl::TaggedFixedString<MemStreamCharType, N, CaptTag>;

        using Dictionary =
            imp::Dictionary<MemStreamCharType>;

        template<typename Fn>
        struct __wrapper : public Fn {};

        template<Pattern<CharT, CaptTag, UserData> Lhs, Pattern<CharT, CaptTag, UserData> Rhs>
        friend Pattern<CharT, CaptTag, UserData> auto
        constexpr operator>>(const __wrapper<Lhs>& lhs, const __wrapper<Rhs>& rhs) {
            return __wrapper{[tpl = std::make_tuple(lhs, rhs)]
            (MemStream& stream, Captures& captures, UserData usr_val) -> Match {
                Match
                    mLhs    = std::get<0>(tpl)(stream, captures, usr_val);
                if (mLhs)
                    mLhs += std::get<1>(tpl)(stream, captures, usr_val);
                return mLhs;
            }};
        }

        template<Pattern<CharT, CaptTag, UserData> Lhs, Pattern<CharT, CaptTag, UserData> Rhs>
        friend Pattern<CharT, CaptTag, UserData> auto
        constexpr operator|(const __wrapper<Lhs>& lhs, const __wrapper<Rhs>& rhs) {
            return __wrapper{[tpl = std::make_tuple(lhs, rhs)]
            (MemStream& stream, Captures& captures, UserData usr_val) -> Match {
                intptr_t
                    iBegin  = stream.GetPos();
                size_t
                    uCptCnt = captures.size();
                Match
                    mLhs    = std::get<0>(tpl)(stream, captures, usr_val);
                if (!mLhs) {
                    __impl::RestoreState(iBegin, uCptCnt, stream, captures);
                    mLhs    = std::get<1>(tpl)(stream, captures, usr_val);
                }

                return mLhs;
            }};
        }

        template<Pattern<CharT, CaptTag, UserData> Lhs, Handler<CharT, CaptTag, UserData> Rhs>
        friend Pattern<CharT, CaptTag, UserData> auto
        constexpr operator/(const __wrapper<Lhs>& fn, const __wrapper<Rhs>& handler) {
            return __wrapper{[tpl = std::make_tuple(fn, handler)]
            (MemStream& stream, Captures& captures, UserData usr_val) -> Match {
                return std::get<1>(tpl)(
                    stream,
                    std::get<0>(tpl)(
                        stream,
                        captures,
                        usr_val),
                    captures,
                    usr_val);
            }};
        }

        template<FixedString strMatch>
        static Pattern<CharT, CaptTag, UserData> auto
        constexpr Str() {
            return __wrapper{[]
            (MemStream& stream, Captures&, UserData) -> Match {
                intptr_t
                    iBegin  = stream.GetPos();
                for (size_t i = 0; i != strMatch.size(); ++i) {
                    auto optc   = stream.Read();
                    if (!optc || strMatch[i] != *optc) {
                        intptr_t
                            iEnd    = stream.GetPos();
                        return Match(iBegin, iEnd, false);
                    }
                }

                intptr_t
                    iEnd    = stream.GetPos();
                return Match(iBegin, iEnd);
            }};
        }

        template<CharSet chset>
        static Pattern<CharT, CaptTag, UserData> auto
        constexpr Set() {
            return __wrapper{[]
            (MemStream& stream, Captures&, UserData) -> Match {
                intptr_t
                    iBegin  = stream.GetPos();
                auto optc   = stream.Read();
                intptr_t
                    iEnd    = stream.GetPos();

                return Match(iBegin, iEnd, optc.has_value() && chset.contains(*optc));
            }};
        }

        template<CharSet chset>
        static Pattern<CharT, CaptTag, UserData> auto
        constexpr NegSet() {
            return __wrapper{[]
            (MemStream& stream, Captures&, UserData) -> Match {
                intptr_t
                    iBegin  = stream.GetPos();
                auto optc   = stream.Read();
                intptr_t
                    iEnd    = stream.GetPos();

                return Match(iBegin, iEnd, optc.has_value() && !chset.contains(*optc));
            }};
        }

        static Pattern<CharT, CaptTag, UserData> auto
        constexpr AnyChar() {
            return __wrapper{[]
            (MemStream& stream, Captures&, UserData) -> Match {
                intptr_t
                    iBegin  = stream.GetPos();
                auto optc   = stream.Read();
                intptr_t
                    iEnd    = stream.GetPos();

                return Match(iBegin, iEnd, optc.has_value());
            }};
        }

        static Pattern<CharT, CaptTag, UserData> auto
        constexpr NoChars() {
            return __wrapper{[]
            (MemStream& stream, Captures&, UserData) -> Match {
                intptr_t
                    iBegin  = stream.GetPos();
                auto optc   = stream.Read();
                intptr_t
                    iEnd    = stream.GetPos();

                return Match(iBegin, iEnd, !optc.has_value());
            }};
        }

        template<size_t n>
            requires (n > 0)
        static Pattern<CharT, CaptTag, UserData> auto
        constexpr UpTo(const Pattern<CharT, CaptTag, UserData> auto& fn) {
            return __wrapper{[fn]
            (MemStream& stream, Captures& captures, UserData usr_val) -> Match {
                intptr_t
                    iBegin  = stream.GetPos();
                Match
                    mAcc    = Match(iBegin, 0uz);
                for (size_t i = 0; i != n; ++i) {
                    size_t
                        uCptCnt = captures.size();
                    Match
                        mCur    = fn(stream, captures, usr_val);
                    if (!mCur) {
                        __impl::RestoreState(mAcc.End(), uCptCnt, stream, captures);
                        break;
                    }

                    mAcc    += mCur;
                }

                return mAcc;
            }};
        }

        template<size_t n>
        static Pattern<CharT, CaptTag, UserData> auto
        constexpr AtLeast(const Pattern<CharT, CaptTag, UserData> auto& fn) {
            return __wrapper{[fn]
            (MemStream& stream, Captures& captures, UserData usr_val) -> Match {
                intptr_t
                    iBegin  = stream.GetPos();
                Match
                    mAcc    = Match(iBegin, 0uz);
                for (size_t i = 0; i != n; ++i) {
                    mAcc    += fn(stream, captures, usr_val);
                    if (!mAcc)
                        return mAcc;
                }

                while (true) {
                    size_t
                        uCptCnt = captures.size();
                    Match
                        mCur    = fn(stream, captures, usr_val);
                    if (!mCur) {
                        __impl::RestoreState(mAcc.End(), uCptCnt, stream, captures);
                        break;
                    }

                    mAcc += mCur;
                }

                return mAcc;
            }};
        }

        template<size_t n>
            requires (n > 0)
        static Pattern<CharT, CaptTag, UserData> auto
        constexpr Exactly(const Pattern<CharT, CaptTag, UserData> auto& fn) {
            return __wrapper{[fn]
            (MemStream& stream, Captures& captures, UserData usr_val) -> Match {
                intptr_t
                    iBegin  = stream.GetPos();
                Match
                    mAcc    = Match(iBegin, 0uz);
                for (size_t i = 0; i != n; ++i) {
                    mAcc    += fn(stream, captures, usr_val);
                    if (!mAcc)
                        break;
                }

                return mAcc;
            }};
        }

        static Pattern<CharT, CaptTag, UserData> auto
        constexpr Opt(const Pattern<CharT, CaptTag, UserData> auto& fn) {
            return UpTo<1>(fn);
        }

        static Pattern<CharT, CaptTag, UserData> auto
        constexpr Any(const Pattern<CharT, CaptTag, UserData> auto& fn) {
            return AtLeast<0>(fn);
        }

        static Pattern<CharT, CaptTag, UserData> auto
        constexpr Some(const Pattern<CharT, CaptTag, UserData> auto& fn) {
            return AtLeast<1>(fn);
        }

        template<CaptTag capt_tag = {}>
        static Pattern<CharT, CaptTag, UserData> auto
        constexpr CaptGr(const Pattern<CharT, CaptTag, UserData> auto& fn) {
            return __wrapper{[fn]
            (MemStream& stream, Captures& captures, UserData usr_val) -> Match {
                Captures
                    inner_captures;
                Match
                    mCur    = fn(stream, inner_captures, usr_val);
                if (mCur) {
                    captures.emplace_back(
                        mCur, capt_tag,
                        std::move(inner_captures));
                }

                return mCur;
            }};
        }

        template<CaptTag capt_tag = {}>
        static Pattern<CharT, CaptTag, UserData> auto
        constexpr CaptGr(const Pattern<CharT, CaptTag, UserData> auto& fn, const Handler<CharT, CaptTag, UserData> auto& handler) {
            return __wrapper{[tpl = std::make_tuple(fn, handler)]
            (MemStream& stream, Captures& captures, UserData usr_val) -> Match {
                Captures
                    inner_captures;
                Match
                    mCur    = std::get<1>(tpl)(
                                stream,
                                std::get<0>(tpl)(
                                    stream,
                                    inner_captures,
                                    usr_val),
                                inner_captures,
                                usr_val);
                if (mCur) {
                    captures.emplace_back(
                        mCur, capt_tag,
                        std::move(inner_captures));
                }

                return mCur;
            }};
        }

        template<CaptTag capt_tag = {}>
        static Pattern<CharT, CaptTag, UserData> auto
        constexpr Capt(const Pattern<CharT, CaptTag, UserData> auto& fn) {
            return __wrapper{[fn]
            (MemStream& stream, Captures& captures, UserData usr_val) -> Match {
                Match
                    mCur    = fn(stream, captures, usr_val);
                if (mCur) {
                    captures.emplace_back(
                        mCur, capt_tag);
                }

                return mCur;
            }};
        }

        template<CaptTag capt_tag>
        static Pattern<CharT, CaptTag, UserData> auto
        CaptMerge(const Pattern<CharT, CaptTag, UserData> auto& fn) {
            return __wrapper{[fn]
            (MemStream& stream, Captures& captures, UserData usr_val) -> Match {
                Captures
                    inner_captures;
                Match
                    mCur    = fn(stream, inner_captures, usr_val);
                if (mCur) {
                    if (!captures.empty()) {
                        Capture&
                            captLast    = captures.back();
                        captLast.tag    = capt_tag;
                        captLast.match  += mCur;
                        for (auto& c : inner_captures) {
                            captLast.children
                                .push_back(std::move(c));
                        }
                    }
                    else
                        mCur.Toggle();
                }

                return mCur;
            }};
        }

        template<FixedString... args>
            requires (sizeof...(args) != 0)
        static Pattern<CharT, CaptTag, UserData> auto
        constexpr Dict() {
            static const Dictionary
                dict = { args... };

            return __wrapper{[]
            (MemStream& stream, Captures&, UserData) -> Match {
                intptr_t
                    iBegin  = stream.GetPos(),
                    iEnd    = iBegin;
                typename Dictionary::DictMatch
                    dm      = dict.StartMatch();
                std::optional<MemStreamCharType>
                    optc    = {};
                while ((bool)(optc = stream.Read())) {
                    dm      = dict.NextMatch(dm, *optc);
                    if (!dm) {
                        if (iBegin == iEnd) {
                            iEnd = stream.GetPos();
                            return Match{ iBegin, iEnd, false };
                        }
                        else
                            break;
                    }
                    if (dm.AtLeafSegmentEnd())
                        iEnd = stream.GetPos();
                }

                stream.SetPos(iEnd);
                return Match{ iBegin, iEnd, iBegin != iEnd };
            }};
        }

        template<FixedString... args>
            requires (sizeof...(args) != 0)
        static Pattern<CharT, CaptTag, UserData> auto
        constexpr NegDict(const Pattern<CharT, CaptTag, UserData> auto& fn) {
            static const Dictionary
                dict = { args... };

            return __wrapper{[fn]
            (MemStream& stream, Captures& captures, UserData usr_val) -> Match {
                Match
                    m   = fn(stream, captures, usr_val);
                if (m) {
                    imp::StringView<CharT>
                        strvMatch   = m.GetStringView(stream);
                    MemStream
                        streamMatch = { strvMatch };
                    intptr_t
                        iLastMatch  = -1;

                    typename Dictionary::DictMatch
                        dm          = dict.StartMatch();
                    std::optional<MemStreamCharType>
                        optc;
                    while ((optc = streamMatch.Read())) {
                        dm  = dict.NextMatch(dm, *optc);
                        if (!dm)
                            return m;
                        else if (dm.AtLeafSegmentEnd())
                            iLastMatch = streamMatch.GetPos();
                    }

                    streamMatch.SetPos(iLastMatch);
                    if (iLastMatch == streamMatch.End())
                        m.Toggle();
                }

                return m;
            }};
        }

        template<TaggedFixedString... args>
            requires (sizeof...(args) != 0)
        static Pattern<CharT, CaptTag, UserData> auto
        constexpr CaptDict() {
            static constexpr CaptTag
                lpCaptTags[]    = { args.capt_tag... };
            static const Dictionary
                dict            = { args.capt_str... };

            return __wrapper{[]
            (MemStream& stream, Captures& captures, UserData) -> Match {
                intptr_t
                    iBegin  = stream.GetPos(),
                    iEnd    = iBegin;

                typename Dictionary::DictMatch
                    dm      = dict.StartMatch();
                std::optional<MemStreamCharType>
                    optc    = {};
                uhalfptr_t
                    uWordID = 0;
                while ((bool)(optc = stream.Read())) {
                    dm      = dict.NextMatch(dm, *optc);
                    if (!dm) {
                        if (iBegin == iEnd) {
                            iEnd = stream.GetPos();
                            return Match{ iBegin, iEnd, false };
                        }
                        else
                            break;
                    }
                    if (dm.AtLeafSegmentEnd()) {
                        iEnd    = stream.GetPos();
                        uWordID = dm.WordID();
                    }
                }

                stream.SetPos(iEnd);
                if (iBegin != iEnd) {
                    Match
                        mCur    = { iBegin, iEnd, true };

                    assert(uWordID > 0 && uWordID <= sizeof...(args));
                    captures.emplace_back(
                        mCur, lpCaptTags[uWordID - 1]);

                    return mCur;
                }
                else
                    return Match{ iBegin, iEnd, false };
            }};
        };

        static Pattern<CharT, CaptTag, UserData> auto
        constexpr LookAhead(const Pattern<CharT, CaptTag, UserData> auto& fn) {
            return __wrapper{[fn]
            (MemStream& stream, Captures& captures, UserData usr_val) -> Match {
                intptr_t
                    iBegin  = stream.GetPos();
                size_t
                    uCptCnt = captures.size();
                Match
                    mCur    = fn(stream, captures, usr_val);
                __impl::RestoreState(iBegin, uCptCnt, stream, captures);
                return Match(iBegin, 0uz, mCur.Good());
            }};
        }

        static Pattern<CharT, CaptTag, UserData> auto
        constexpr Not(const Pattern<CharT, CaptTag, UserData> auto& fn) {
            return [fn]
            (MemStream& stream, Captures& captures, UserData usr_val) -> Match {
                Match
                    mCur    = fn(stream, captures, usr_val);
                mCur.Toggle();
                return mCur;
            };
        }

        using CRule =
            Match(*)(MemStream&, Captures&, UserData);

        template<CRule fn>
        static Pattern<CharT, CaptTag, UserData> auto
        constexpr Fn() {
            return __wrapper{[]
            (MemStream& s, Captures& g, UserData u) -> Match {
                return fn(s, g, u);
            }};
        }

        using CHandler =
            Match(*)(MemStream&, Match, CaptureView, UserData);

        template<CHandler fn>
        static Handler<CharT, CaptTag, UserData> auto
        constexpr Fn() {
            return __wrapper{[]
            (MemStream& s, Match m, CaptureView c, UserData u) -> Match {
                return fn(s, m, c, u);
            }};
        }

        static Match
        constexpr Eval(const Pattern<CharT, CaptTag, UserData> auto& fn, MemStream& stream, Captures& captures, UserData usr_val = {}) {
            return fn(stream, captures, usr_val);
        }

        static Match
        constexpr Eval(const Pattern<CharT, CaptTag, UserData> auto& fn, MemStream& stream, UserData usr_val = {}) {
            Captures
                captures;
            return Eval(fn, stream, captures, usr_val);
        }
    };
}