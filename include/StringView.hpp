#pragma once
static_assert(__cplusplus >= 202302L, "requires C++23 minimum version");

#include <string_view>
#include <boost/locale/utf.hpp>

namespace imp {
    template<typename CharT>
    class StringView :
        private std::basic_string_view<CharT>
    {
    public:
        using std::basic_string_view<CharT>::basic_string_view;

        using std::basic_string_view<CharT>::npos;

        using typename std::basic_string_view<CharT>::traits_type;
        using typename std::basic_string_view<CharT>::value_type;
        using typename std::basic_string_view<CharT>::pointer;
        using typename std::basic_string_view<CharT>::const_pointer;
        using typename std::basic_string_view<CharT>::reference;
        using typename std::basic_string_view<CharT>::const_reference;
        using typename std::basic_string_view<CharT>::const_iterator;
        using typename std::basic_string_view<CharT>::iterator;
        using typename std::basic_string_view<CharT>::const_reverse_iterator;
        using typename std::basic_string_view<CharT>::reverse_iterator;
        using typename std::basic_string_view<CharT>::size_type;
        using typename std::basic_string_view<CharT>::difference_type;

        using std::basic_string_view<CharT>::begin;
        using std::basic_string_view<CharT>::cbegin;

        using std::basic_string_view<CharT>::end;
        using std::basic_string_view<CharT>::cend;

        using std::basic_string_view<CharT>::rbegin;
        using std::basic_string_view<CharT>::crbegin;

        using std::basic_string_view<CharT>::rend;
        using std::basic_string_view<CharT>::crend;

        using std::basic_string_view<CharT>::operator[];
        using std::basic_string_view<CharT>::at;
        using std::basic_string_view<CharT>::front;
        using std::basic_string_view<CharT>::back;
        using std::basic_string_view<CharT>::data;

        using std::basic_string_view<CharT>::size;
        using std::basic_string_view<CharT>::max_size;
        using std::basic_string_view<CharT>::empty;

        using std::basic_string_view<CharT>::remove_prefix;
        using std::basic_string_view<CharT>::remove_suffix;

        using std::basic_string_view<CharT>::compare;
        using std::basic_string_view<CharT>::starts_with;
        using std::basic_string_view<CharT>::ends_with;
        using std::basic_string_view<CharT>::contains;
        using std::basic_string_view<CharT>::find;
        using std::basic_string_view<CharT>::rfind;
        using std::basic_string_view<CharT>::find_first_of;
        using std::basic_string_view<CharT>::find_last_of;
        using std::basic_string_view<CharT>::find_first_not_of;
        using std::basic_string_view<CharT>::find_last_not_of;

        constexpr
        StringView() = default;

        constexpr auto
        operator<=>(const StringView& strv) const noexcept = default;

        constexpr
        StringView(std::basic_string_view<CharT> strv) :
            std::basic_string_view<CharT>{strv} {};

        constexpr size_t
        length() const noexcept {
            namespace utf =
                boost::locale::utf;

            auto
                itCur   = this->begin();
            size_t
                uLength = 0;
            while (utf::is_valid_codepoint(utf::utf_traits<CharT>::decode(itCur, this->end()))) {
                uLength++;
            }

            return uLength;
        }

        constexpr StringView
        substr(size_t uSplitPos, size_t uCount = npos) const noexcept {
            const std::basic_string_view<CharT>&
                self = *this;
            return self.substr(uSplitPos, uCount);
        }
    };

    template<>
    class StringView<char> :
        public std::string_view
    {
    public:
        using std::string_view::basic_string_view;

        constexpr
        StringView() = default;

        constexpr
        StringView(std::string_view strv) :
            std::string_view{strv} {}
    };
}