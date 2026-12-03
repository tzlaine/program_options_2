// Copyright (C) 2020 T. Zachary Laine
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
#ifndef BOOST_PROGRAM_OPTIONS_2_ARG_VIEW_HPP
#define BOOST_PROGRAM_OPTIONS_2_ARG_VIEW_HPP

#include <boost/program_options_2/config.hpp>

#include <boost/assert.hpp>
#include <boost/stl_interfaces/iterator_interface.hpp>
#include <boost/stl_interfaces/view_interface.hpp>
#include <boost/text/transcode_view.hpp>

#include <algorithm>
#include <iterator>

#if defined(_MSC_VER)
#include <cctype>
#endif


namespace boost { namespace program_options_2 {

    namespace detail {
        template<typename Char>
        struct arg_iter : stl_interfaces::proxy_iterator_interface<
                              std::random_access_iterator_tag,
                              std::string_view>
        {
            arg_iter() = default;
            arg_iter(Char ** ptr, std::string & scratch) :
                it_(ptr), scratch_(&scratch)
            {
                BOOST_ASSERT(ptr);
            }

            std::string_view operator*() const
            {
                scratch_->assign_range(
                    std::basic_string_view(*it_) | text::as_utf8);
                return *scratch_;
            }

            stl_interfaces::proxy_arrow_result<std::string_view>
            operator->() const
            {
                return {operator*()};
            }

        private:
            friend stl_interfaces::access;
            Char **& base_reference() noexcept { return it_; }
            Char ** base_reference() const noexcept { return it_; }
            Char ** it_ = nullptr;
            std::string * scratch_ = nullptr;
        };
    }

    /** A view of the tokens in `[argv, argv + argc)'.  Each element of the
        view is a `std::string_view<Char>`. */
    template<typename Char>
    struct arg_view : stl_interfaces::view_interface<arg_view<Char>>
    {
        using iterator = detail::arg_iter<Char>;

        arg_view() : scratch_(std::make_unique<std::string>()) {}
        arg_view(int argc, Char ** argv) :
            argc_(argc), argv_(argv), scratch_(std::make_unique<std::string>())
        {}

        iterator begin() const { return iterator(argv_, *scratch_); }
        iterator end() const { return iterator(argv_ + argc_, *scratch_); }

    private:
        int argc_ = 0;
        Char ** argv_ = nullptr;
        std::unique_ptr<std::string> scratch_{};
    };

#if defined(BOOST_PROGRAM_OPTIONS_2_DOXYGEN) || defined(_MSC_VER)

    namespace detail {
        template<typename Char>
        struct winmain_arg_iter : stl_interfaces::proxy_iterator_interface<
                                      std::forward_iterator_tag,
                                      std::string_view>
        {
            winmain_arg_iter() = default;

            explicit winmain_arg_iter(
                Char const * ptr,
                std::basic_string<Char> & current,
                std::string & scratch) :
                ptr_(ptr), current_(&current), scratch_(&scratch)
            {
                BOOST_ASSERT(ptr);
                operator++();
            }

            std::string_view operator*() const
            {
                scratch_->assign_range(*current_ | text::as_utf8);
                return *scratch_;
            }

            stl_interfaces::proxy_arrow_result<std::string_view>
            operator->() const
            {
                return {operator*()};
            }

            winmain_arg_iter & operator++()
            {
                current_->clear();

                text::null_sentinel last;

                ptr_ = std::ranges::find_if(ptr_, last, [](unsigned char c) {
                    return !std::isspace(c);
                });

                if (ptr_ == last)
                    return *this;

                bool in_quotes = false;
                int backslashes = 0;

                for (; ptr_ != last; ++ptr_) {
                    if (*ptr_ == '"') {
                        if (backslashes % 2 == 0) {
                            current_->append(backslashes / 2, '\\');
                            in_quotes = !in_quotes;
                        } else {
                            current_->append(backslashes / 2, '\\');
                            *current_ += '"';
                        }
                        backslashes = 0;
                    } else if (*ptr_ == '\\') {
                        ++backslashes;
                    } else {
                        if (backslashes) {
                            current_->append(backslashes, '\\');
                            backslashes = 0;
                        }
                        if (std::isspace((unsigned char)*ptr_) && !in_quotes)
                            return *this;
                        else
                            *current_ += *ptr_;
                    }
                }

                if (backslashes)
                    current_->append(backslashes, '\\');

                return *this;
            }

            friend bool
            operator==(winmain_arg_iter lhs, text::null_sentinel rhs) noexcept
            {
                return lhs.ptr_ == rhs;
            }

            using base_type = stl_interfaces::proxy_iterator_interface<
                std::forward_iterator_tag,
                std::string_view>;
            using base_type::operator++;

        private:
            Char const * ptr_ = nullptr;
            std::basic_string<Char> * current_ = nullptr;
            std::string * scratch_ = nullptr;
        };
    }

    /** A view of the tokens in teh command line passed to `WinMain()`.  Each
        element of the view is a `std::string_view<Char>`. */
    template<typename Char>
    struct winmain_arg_view
        : stl_interfaces::view_interface<winmain_arg_view<Char>>
    {
        using iterator = winmain_arg_iter<Char>;

        winmain_arg_view() :
            current_(std::make_unique<std::basic_string<Char>>()),
            scratch_(std::make_unique<std::string>())
        {}
        winmain_arg_view(Char const * args) :
            args_(args),
            current_(std::make_unique<std::basic_string<Char>>()),
            scratch_(std::make_unique<std::string>())
        {}

        iterator begin() const { return iterator(args_, *current_, *scratch_); }
        text::null_sentinel end() const { return text::null_sentinel{}; }

    private:
        Char const * args_ = nullptr;
        std::unique_ptr<std::basic_string<Char>> current_;
        std::unique_ptr<std::string> scratch_{};
    };

#endif

    namespace detail {
        template<typename IStreamIter>
        struct response_file_arg_iter
            : stl_interfaces::proxy_iterator_interface<
                  std::input_iterator_tag,
                  std::string_view>
        {
            using iterator_category = std::input_iterator_tag;

            response_file_arg_iter() = default;

            explicit response_file_arg_iter(
                IStreamIter it, std::string & scratch) :
                it_(it), scratch_(&scratch)
            {
                operator++();
            }

            std::string_view operator*() const { return *scratch_; }

            stl_interfaces::proxy_arrow_result<std::string_view>
            operator->() const
            {
                return {operator*()};
            }

            response_file_arg_iter & operator++()
            {
                scratch_->clear();

                IStreamIter last;
                auto skip_comment = [&] {
                    it_ = std::ranges::find_if(it_, last, [&](unsigned char c) {
                        return 0xa <= c && c <= 0xd;
                    });
                    if (*it_ == 0xa)
                        ++it_;
                };
                auto skip_ws = [&] {
                    it_ = std::ranges::find_if(it_, last, [&](unsigned char c) {
                        return !std::isspace(c);
                    });
                };
                auto skip = [&] {
                    while (it_ != last) {
                        char const c = *it_;
                        if (std::isspace(c))
                            skip_ws();
                        else if (c == '#')
                            skip_comment();
                        else
                            break;
                    }
                };
                auto final_business = [&] {
                    skip();
                    if (2u <= scratch_->size() && scratch_->front() == '"' &&
                        scratch_->back() == '"') {
                        *scratch_ = std::string_view(
                            scratch_->data() + 1, scratch_->size() - 2);
                    }
                    if (it_ == last)
                        just_before_end_ = true;
                };

                skip();
                if (it_ == last) {
                    just_before_end_ = false;
                    return *this;
                }

                bool in_quotes = false;

                while (it_ != last) {
                    char const c = *it_++;
                    if (c == '"') { // unescaped quote
                        *scratch_ += c;
                        in_quotes = !in_quotes;
                        if (!in_quotes) {
                            final_business();
                            return *this;
                        }
                    } else if (in_quotes && c == '\\') {
                        if (it_ == last) {
                            *scratch_ += c;
                        } else {
                            char const next_c = *it_++;
                            if (next_c != '\\' && next_c != '"')
                                *scratch_ += c;
                            *scratch_ += next_c;
                        }
                    } else if (std::isspace((unsigned char)c) && !in_quotes) {
                        final_business();
                        return *this;
                    } else if (c == '#' && !in_quotes) {
                        final_business();
                        return *this;
                    } else {
                        *scratch_ += c;
                    }
                }

                final_business();
                return *this;
            }

            friend bool operator==(
                response_file_arg_iter lhs, response_file_arg_iter rhs) noexcept
            {
                return lhs.just_before_end_ == rhs.just_before_end_ &&
                       lhs.it_ == rhs.it_;
            }

            using base_type = stl_interfaces::proxy_iterator_interface<
                std::input_iterator_tag,
                std::string_view>;
            using base_type::operator++;

        private:
            IStreamIter it_;
            std::string * scratch_ = nullptr;
            bool just_before_end_ = false;
        };

        struct response_file_arg_view
            : stl_interfaces::view_interface<response_file_arg_view>
        {
            using iterator =
                response_file_arg_iter<std::istream_iterator<char>>;

            response_file_arg_view() : scratch_(std::make_unique<std::string>())
            {}
            response_file_arg_view(std::istream & is) :
                is_(&is), scratch_(std::make_unique<std::string>())
            {}

            iterator begin() const { return iterator(*is_, *scratch_); }
            iterator end() const { return {}; }

        private:
            std::istream * is_ = nullptr;
            std::unique_ptr<std::string> scratch_{};
        };
    }

}}

#endif
