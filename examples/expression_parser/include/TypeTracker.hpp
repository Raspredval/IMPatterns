#pragma once
#include <set>
#include "StringView.hpp"

class TypeTracker {
public:
    TypeTracker() :
        setTypes{u8"int", u8"float", u8"bool"} {}

    bool
    HasType(imp::StringView<char8_t> strvTypename) const noexcept {
        return this->setTypes.contains(strvTypename);
    }

private:
    std::set<imp::StringView<char8_t>>
        setTypes;
};