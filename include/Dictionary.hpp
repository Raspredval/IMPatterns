#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include "FixedString.hpp"
#include "SizedTypes.hpp"
#include "Vector.hpp"

#include <string_view>
#include <cassert>


namespace imp {
    template<typename CharT>
    class Dictionary {
        using string_view =
            std::basic_string_view<CharT>;

        struct NodeData {
            const CharT*
                lpcSegment  = nullptr;
            uhalfptr_t
                uLength     = 0,
                uWordID     = 0;

            NodeData() = default;

            NodeData(string_view strvData, uhalfptr_t uWordID = 0) :
                lpcSegment(strvData.data()),
                uLength((uhalfptr_t)strvData.size()),
                uWordID(uWordID)
            {
                assert(!strvData.empty() && strvData.data() != nullptr);
                assert(!(strvData.size() > uhalfptr_max));
            }

            std::pair<NodeData, NodeData>
            split(size_t uWhere) const {
                string_view
                    strvNode    = (string_view)*this,
                    strvPrefix  = strvNode.substr(0, uWhere),
                    strvPostfix = strvNode.substr(uWhere);
                return {
                    NodeData{ strvPrefix,   0               },
                    NodeData{ strvPostfix,  this->uWordID   }
                };
            }

            operator
            string_view() const noexcept {
                return { this->lpcSegment, this->uLength };
            }
        };

        struct Node {
            NodeData
                ndt;
            Vector<Node>
                vecChildren;
        };

    public:
        class DictMatch {
            friend class Dictionary;
        public:
            DictMatch() = default;

            DictMatch(const Node& refNode) :
                lpNode(&refNode),
                uMatchLen(1) {}

            bool
            AtSegmentEnd() const noexcept {
                assert(this->lpNode);
                const NodeData&
                    ndt = this->lpNode->ndt;
                return ndt.uLength == this->uMatchLen;
            }

            bool
            IsLeafSegment() const noexcept {
                assert(this->lpNode);
                const NodeData&
                    ndt = this->lpNode->ndt;
                return (ndt.uWordID != 0);
            }

            bool
            AtLeafSegmentEnd() const noexcept {
                assert(this->lpNode);
                const NodeData&
                    ndt = this->lpNode->ndt;
                return (ndt.uWordID != 0) && (ndt.uLength == this->uMatchLen);
            }

            uhalfptr_t
            WordID() const noexcept {
                assert(this->lpNode);
                const NodeData&
                    ndt = this->lpNode->ndt;
                return ndt.uWordID;
            }

            size_t
            Length() const noexcept {
                return this->uMatchLen;
            }

            bool
            Good() const noexcept {
                return (bool)this->lpNode;
            }

            operator
            bool() const noexcept {
                return this->Good();
            }

        private:
            const Node*
                lpNode      = nullptr;
            size_t
                uMatchLen   = 0;
        };

        template<size_t... n>
        Dictionary(const imp::FixedString<CharT, n>&... args) {
            uhalfptr_t
                uWordID = 1;
            ([this] (string_view strvInsert, uhalfptr_t uWordID) {
                this->insertImpl(this->vecRoot, strvInsert, uWordID);
            } ((string_view)args, uWordID++), ...);
        }

        DictMatch
        StartMatch() const {
            return DictMatch{};
        }

        DictMatch
        NextMatch(DictMatch m, char c) const {
            if (!m)
                return matchChar(this->vecRoot, c);

            const NodeData&
                ndt = m.lpNode->ndt;
            if (m.uMatchLen < ndt.uLength) {
                if (ndt.lpcSegment[m.uMatchLen] == c) {
                    m.uMatchLen++;
                    return m;
                }
                else
                    return DictMatch{};
            }
            else {
                return matchChar(m.lpNode->vecChildren, c);
            }
        }

    private:
        static size_t
        commonPrefix(string_view strvA, string_view strvB) {
            size_t
                uLength = std::min(strvA.size(), strvB.size());
            for (size_t i = 0; i != uLength; ++i) {
                if (strvA[i] != strvB[i])
                    return i;
            }

            return uLength;
        }

        static DictMatch
        matchChar(const Vector<Node>& vecNodes, char c) {
            for (const Node& refNode : vecNodes) {
                const NodeData&
                    ndt = refNode.ndt;
                if (ndt.lpcSegment[0] == c)
                    return DictMatch(refNode);
            }

            return DictMatch{};
        }

        static void
        insertImpl(Vector<Node>& vecNodes, string_view strvInsert, uhalfptr_t uWordID) {
            assert(uWordID != 0);

            for (Node& refNode : vecNodes) {
                string_view
                    strvNode    = refNode.ndt;
                size_t
                    uPrefLen    = commonPrefix(strvNode, strvInsert);

                if (uPrefLen != 0) {
                    if (uPrefLen != strvNode.size()) {
                        auto[ndtPrefix, ndtSuffix] =
                            refNode.ndt.split(uPrefLen);

                        refNode = Node {
                            ndtPrefix,
                            Vector<Node> {
                                Node {
                                    ndtSuffix,
                                    std::move(refNode.vecChildren)
                                }
                            }
                        };
                    }

                    if (strvInsert.size() == uPrefLen) {
                        refNode.ndt.uWordID = uWordID;
                        return;
                    }
                    else {
                        strvInsert.remove_prefix(uPrefLen);
                        return insertImpl(refNode.vecChildren, strvInsert, uWordID);
                    }
                }
            }

            vecNodes.emplace_back(
                NodeData{ strvInsert, uWordID },
                Vector<Node>{}
            );
        }

        Vector<Node>
            vecRoot;
    };

    using AsciiDictionary =
        Dictionary<char>;

    using UTF8Dictionary =
        Dictionary<char8_t>;

    using UTF16Dictionary =
        Dictionary<char16_t>;

    using UTF32Dictionary =
        Dictionary<char32_t>;
}