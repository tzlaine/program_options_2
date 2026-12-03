// Copyright (C) 2026 T. Zachary Laine
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
#ifndef BOOST_PROGRAM_OPTIONS_2_PARSE_COMMAND_LINE_HPP
#define BOOST_PROGRAM_OPTIONS_2_PARSE_COMMAND_LINE_HPP

#include <boost/program_options_2/fwd.hpp>
#include <boost/program_options_2/arg_view.hpp>
#include <boost/program_options_2/concepts.hpp>
#include <boost/program_options_2/detail/validation.hpp>
#include <boost/text/case_mapping.hpp>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <debugging>
#include <meta>
#include <optional>
#include <span>
#include <tuple>
#include <variant>

#ifdef BOOST_PROGRAM_OPTIONS_2_TESTING
#define BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg)                           \
    throw std::invalid_argument(msg)
#else
#define BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg)                           \
    std::consteval_error_str("error", msg)
#endif

#define BARRY_LOOK_HERE 0

namespace boost::program_options_2 { //
    namespace v2_dtl {
        template<typename T>
        concept string_appendable = requires(T x, std::string s) {
            { s += x };
        };
        template<string_appendable T, string_appendable... Ts>
        consteval const char * to_static_string(T && x, Ts &&... xs)
        {
            std::string msg;
            msg += x;
            [[maybe_unused]] auto const b = ((msg += xs, 1) && ...);
            return std::define_static_string(msg);
        }

        template<typename... Args>
        std::string print_placeholder_string(
            std::string_view fmt, bool end_with_newline, Args &&... args)
        {
            std::string retval = std::format(std::dynamic_format(fmt), args...);
            if (end_with_newline)
                retval += '\n';
            return retval;
        }

        inline std::string print_parse_error(
            customizable_strings const & strings,
            detail::parse_option_error error,
            std::string_view cl_arg_or_opt_name,
            std::string_view opt_name = {})
        {
            auto const error_str = strings.parse_errors[(int)error - 1];
            return v2_dtl::print_placeholder_string(
                error_str, true, cl_arg_or_opt_name, opt_name);
        }

        inline customizable_strings const default_strs;

        consteval std::meta::info namespace_of(std::meta::info t)
        {
            while (std::meta::has_parent(t)) {
                t = parent_of(t);
                if (is_namespace(t))
                    return t;
            }
            return ^^::;
        }

        template<typename T, std::meta::info Namespace>
        consteval auto find_constants_of_type()
        {
            std::vector<std::meta::info> retval;
            for (std::meta::info m : members_of(
                     Namespace, std::meta::access_context::unchecked())) {
                if (is_variable(m) && type_of(m) == ^^T const)
                    retval.push_back(m);
            }
            return retval;
        }

        template<std::meta::info Namespace>
        void find_global_constant(customizable_strings const *& result)
        {
            constexpr auto custom_strings = v2_dtl::
                find_constants_of_type<customizable_strings, Namespace>();
            if constexpr (custom_strings.size() == 1u) {
                result = &[:custom_strings[0]:];
            } else if constexpr (1u < custom_strings.size()) {
                std::constexpr_warning_str(
                    "warning",
                    "There are at least two global constants of type "
                    "customizable_strings in the same namespace as the "
                    "settings struct type.  They will not be used; "
                    "customizable_strings{} will be used instead.");
            }
        }

        using validation_function_type = validation_result (*)(
            std::string_view, customizable_strings const &);
        using help_string_function_type =
            std::string (*)(customizable_strings const &);

        validation_result validate_response_file(
            std::string_view file, customizable_strings const & strings)
        {
            std::string scratch;
            namespace fs = std::filesystem;
            fs::path p(file.begin(), file.end());
            std::error_code ec;
            auto const status = fs::status(p, ec);
            if (ec || !fs::exists(status) ||
                status.type() == fs::file_type::unknown) {
                return detail::validation_error(
                    strings.file_not_found, file, scratch);
            }
            if (fs::is_directory(status)) {
                return detail::validation_error(
                    strings.found_directory_not_file, file, scratch);
            }
            if (!std::ifstream(p.string())) {
                return detail::validation_error(
                    strings.cannot_read, file, scratch);
            }
            return validation_result{};
        }

        struct args_t
        {
            int value = 1;
        };

        template<int NumChoices = 0, typename ChoiceType = no_value>
        struct opt
        {
            using choice_type = std::remove_cvref_t<ChoiceType>;

            auto with_validator(validation_function_type validate)
            {
                auto retval = *this;
                retval.validate = validate;
                return retval;
            }
            auto with_display_name(char const * display_name)
            {
                auto retval = *this;
                retval.display_name = display_name;
                return retval;
            }

            char const * names;
            char const * help_text;
            int args = 1;
            bool repeatable = false;
            std::array<choice_type, NumChoices> choices;
            validation_function_type validate = nullptr;
            char const * display_name = nullptr;
        };

        consteval bool is_opt(std::meta::info i_)
        {
            std::meta::info i = std::meta::remove_cv(dealias(i_));
            return has_template_arguments(i) && template_of(i) == ^^opt;
        }

        struct flag
        {
            auto with_display_name(char const * display_name)
            {
                auto retval = *this;
                retval.display_name = display_name;
                return retval;
            }
            char const * names;
            char const * help_text;
            bool repeatable = false;
            char const * display_name = nullptr;
        };

        struct remainder
        {
            auto with_display_name(char const * display_name)
            {
                auto retval = *this;
                retval.display_name = display_name;
                return retval;
            }
            char const * names;
            char const * help_text;
            char const * display_name = nullptr;
        };

        struct version
        {
            char const * names;
            char const * help_text;
        };

        struct help
        {
            auto with_help_string(help_string_function_type help_string)
            {
                auto retval = *this;
                retval.help_string = help_string;
                return retval;
            }
            char const * names;
            char const * help_text;
            help_string_function_type help_string = nullptr;
        };

        struct response_file
        {
            auto with_display_name(char const * display_name)
            {
                auto retval = *this;
                retval.display_name = display_name;
                return retval;
            }
            char const * names;
            char const * help_text;
            char const * display_name;
        };

        struct group
        {
            char const * name;
            char const * help_text;
        };
        struct close_group
        {};

        struct command
        {
            char const * name;
            char const * help_text;
        };

        struct mutex_group
        {
            // excludes the member with the annotation
            std::vector<char const *> other_members;
        };

        template<typename T>
        concept c_string = std::same_as<T, char const *>;

        consteval bool is_command_struct(std::meta::info i)
        {
            if (is_class_type(i)) {
                auto const annotations = annotations_of(i);
                for (auto a : annotations) {
                    if (type_of(a) == ^^command) {
                        return true;
                    }
                }
            }
            return false;
        }
        consteval std::meta::info command_annotation_of(std::meta::info i)
        {
            auto const annotations = annotations_of(i);
            for (auto a : annotations) {
                if (type_of(a) == ^^command) {
                    return a;
                }
            }
            char const * msg = v2_dtl::to_static_string(
                "Missing command() annotation on '", identifier_of(i), "'.");
            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
            return std::meta::info();
        }

        template<
            typename Option,
            typename MemberType,
            auto MemPtr,
            bool Optional,
            bool HasDefault,
            bool Repeatable,
            auto Names,
            auto ExclusiveGroups>
        struct option_wrapper
        {
            using option_type = Option;
            using member_type = MemberType;

            static constexpr bool optional = Optional;
            static constexpr bool has_default = HasDefault;
            static constexpr bool repeatable = Repeatable;
            static constexpr decltype(MemPtr) member_ptr = MemPtr;
            static constexpr std::array names_array = Names;
            static constexpr std::array exclusive_groups = ExclusiveGroups;

            Option option;
            char const * member_identifier;
            int group;
        };

        consteval bool is_wrapped_option(std::meta::info i_)
        {
            std::meta::info i = std::meta::remove_cv(dealias(i_));
            return has_template_arguments(i) &&
                   template_of(i) == ^^option_wrapper;
        }

        template<typename T>
        concept wrapped_option = v2_dtl::is_wrapped_option(^^T);

        template<typename T>
        concept unwrapped_option = !v2_dtl::is_wrapped_option(^^T);

        inline option_wrapper<
            help,
            std::string,
            0,
            true,
            false,
            false,
            std::array<char const *, 1>{""},
            std::array<int, 0>{}>
        default_help(customizable_strings const & strings)
        {
            static std::string const names(strings.default_help_names);
            static std::string const desc(strings.help_description);
            return {{names.c_str(), desc.c_str()}, ""};
        }

        template<typename... Choices>
        struct choice_type;
        template<typename Choice, typename... Choices>
        struct choice_type<Choice, Choices...>
        {
            using type = Choice;
        };
        template<>
        struct choice_type<>
        {
            using type = no_value;
        };
        template<typename... Choices>
        using choice_type_t = typename choice_type<Choices...>::type;

        consteval bool satisfies(
            std::meta::info c,
            std::initializer_list<std::meta::info> const & args)
        {
            return extract<bool>(substitute(c, args));
        }

        consteval bool is_formattable_type(std::meta::info i)
        {
            // clang-format off
            return v2_dtl::satisfies(^^std::formattable, {i, ^^char});
            // clang-format on
        }

        template<typename... Ts>
        consteval bool formattable_all_same_impl()
        {
            if constexpr (sizeof...(Ts)) {
                std::vector<std::meta::info> ts({^^Ts...});
                auto const front = ts.front();
                if (!v2_dtl::is_formattable_type(front))
                    return false;
                for (auto t : ts) {
                    if (t != front)
                        return false;
                }
            }
            return true;
        }
        template<typename... Ts>
        concept formattable_all_same = formattable_all_same_impl<Ts...>();

        consteval bool is_optional(std::meta::info i_)
        {
            std::meta::info i = std::meta::remove_cv(dealias(i_));
            return has_template_arguments(i) &&
                   template_of(i) == ^^std::optional;
        }
        consteval bool is_variant(std::meta::info i_)
        {
            std::meta::info i = std::meta::remove_cv(dealias(i_));
            return has_template_arguments(i) &&
                   template_of(i) == ^^std::variant;
        }

        template<typename T>
        concept sequence_container =
            std::ranges::range<T> &&
            requires(T x, std::ranges::range_value_t<T> val) {
                { x.emplace_back(val) };
            };

        template<typename T, typename ValueType>
        concept sequence_container_of =
            sequence_container<T> &&
            std::same_as<std::ranges::range_value_t<T>, ValueType>;

        template<std::meta::info ValueType = std::meta::info()>
        consteval bool is_sequence_container(std::meta::info i)
        {
            // clang-format off
            if (ValueType == std::meta::info())
                return v2_dtl::satisfies(^^sequence_container, {i});
            else
                return v2_dtl::satisfies(^^sequence_container_of, {i, ValueType});
            // clang-format on
        }

        inline std::tuple<std::string, int> print_option_final(
            int first_column,
            int current_width,
            int max_width,
            std::string && str)
        {
            auto const str_width = detail::estimated_width(str);
            if (max_width < current_width + str_width) {
                str.insert(str.begin(), '\n');
                str.insert(str.begin() + 1, first_column, ' ');
                current_width = first_column;
            } else {
                current_width += str_width;
            }
            return {std::move(str), current_width};
        }

        template<unwrapped_option Option>
        consteval bool has_choices()
        {
            if constexpr (v2_dtl::is_opt(^^Option)) {
                return remove_cvref(^^typename Option::choice_type) !=
                       ^^no_value;
            } else {
                return false;
            }
        }

        template<unwrapped_option Option>
        bool
        is_positional(Option const & opt, customizable_strings const & strings)
        {
            if constexpr (^^Option == ^^remainder)
                return true;
            else if constexpr (!v2_dtl::is_opt(^^Option))
                return false;
            else
                return detail::positional(opt.names, strings);
        }

        template<unwrapped_option Option>
        std::string print_choices(Option const & opt)
        {
            std::string retval;
            if constexpr (
                v2_dtl::has_choices<Option>()) {
                retval += '{';
                bool print_comma = false;
                for (auto const & choice : opt.choices) {
                    if (print_comma)
                        retval += ',';
                    print_comma = true;
                    retval += std::format("{}", choice);
                }
                retval += '}';
            }
            return retval;
        }

        template<unwrapped_option Option>
        char const * display_name(Option const & opt)
        {
            if constexpr (requires { opt.display_name; })
                return opt.display_name;
            else
                return nullptr;
        }

        template<unwrapped_option Option>
        constexpr int args(Option const & opt)
        {
            if constexpr (
                std::same_as<Option, flag> ||
                std::same_as<Option, version> || std::same_as<Option, help>) {
                return 0;
            } else if constexpr (std::same_as<Option, remainder>) {
                return zero_or_more;
            } else if constexpr (v2_dtl::is_opt(^^Option)) {
                return opt.args;
            } else {
                return 1;
            }
        }

        template<unwrapped_option Option>
        constexpr bool repeatable(Option const & opt)
        {
            if constexpr (
                std::same_as<Option, flag> || v2_dtl::is_opt(^^Option)) {
                return opt.repeatable;
            } else {
                return false;
            }
        }

        template<unwrapped_option Option>
        bool optional_arg(Option const & opt)
        {
            int const args = v2_dtl::args(opt);
            return args == zero_or_more || args == zero_or_one;
        }

        template<unwrapped_option Option>
        bool multi_arg(Option const & opt)
        {
            int const args = v2_dtl::args(opt);
            return args == zero_or_more || args == one_or_more;
        }

        constexpr std::string print_uppercase(std::string_view str)
        {
            std::string retval;
            retval.resize(str.size() * 2);
            auto result = text::to_upper(
                str | text::as_utf32, text::utf_32_to_8_out(retval.begin()));
            retval.erase(result.out.base(), retval.end());
            return retval;
        }

        template<typename Names, typename Pred>
        std::string_view first_name_prefer(Names const & names, Pred pred)
        {
            std::string_view prev_name;
            for (auto sv : names) {
                if (pred(sv))
                    return sv;
                if (prev_name.empty())
                    prev_name = sv;
            }
            return prev_name;
        }

        template<typename Names>
        std::string_view first_short_name(
            Names const & names, customizable_strings const & strings)
        {
            return v2_dtl::first_name_prefer(
                names, [&strings](std::string_view sv) {
                    return detail::short_(sv, strings);
                });
        }

        template<typename Names>
        std::string_view first_long_name(
            Names const & names, customizable_strings const & strings)
        {
            return v2_dtl::first_name_prefer(
                names, [&strings](std::string_view sv) {
                    return detail::long_(sv, strings);
                });
        }

        template<wrapped_option Option>
        std::string print_args(
            std::string_view name, Option const & opt, bool print_leading_space)
        {
            std::string retval;

            auto const print_space = [&] {
                if (print_leading_space)
                    retval += ' ';
                print_leading_space = true;
            };

            bool const args_optional =
                v2_dtl::optional_arg(opt.option) && opt.optional;
            if (args_optional) {
                print_space();
                retval += '[';
                print_leading_space = false;
            }

            int const args = v2_dtl::args(opt.option);
            int repetitions = args ? args : 0;
            if (repetitions < 0)
                repetitions = 1;
            for (int i = 0; i < repetitions; ++i) {
                print_space();

                auto const choices_str = v2_dtl::print_choices(opt.option);
                if (!choices_str.empty()) {
                    retval += choices_str;
                    continue;
                }

                auto const display_name = v2_dtl::display_name(opt.option);
                if (!display_name) {
                    retval += v2_dtl::print_uppercase(name);
                } else {
                    retval.append_range(
                        std::string_view(display_name) | text::as_utf8);
                }
            }

            if (v2_dtl::multi_arg(opt.option)) {
                std::string_view const ellipsis = " ...";
                retval.append_range(text::as_utf8(ellipsis));
            }

            if (args_optional)
                retval += ']';

            return retval;
        }

        template<wrapped_option Option>
        std::tuple<std::string, int> print_option(
            customizable_strings const & strings,
            Option const & opt,
            int first_column,
            int current_width,
            int max_width = detail::max_col_width,
            bool for_post_synopsis = false)
        {
            std::string str = " ";

            // TODO: Print default if available (for non-flags).
            const bool positional = v2_dtl::is_positional(opt.option, strings);
            if (opt.optional && !positional && !for_post_synopsis)
                str += '[';

            if (for_post_synopsis) {
                // This, plus the leading space in the first name printed
                // below, gives us a 2-space indent.
                str += ' ';
                auto const display_name = v2_dtl::display_name(opt.option);
                if (v2_dtl::is_positional(opt.option, strings) &&
                    display_name) {
                    str.append_range(
                        std::string_view(display_name) | text::as_utf8);
                } else {
                    bool print_separator = false;
                    for (auto name : opt.names_array) {
                        if (print_separator)
                            str += ", ";
                        print_separator = true;
                        str.append_range(std::string_view(name) | text::as_utf8);
                    }
                }
            } else if (v2_dtl::is_positional(opt.option, strings)) {
                str += v2_dtl::print_args(opt.names_array[0], opt, false);
            } else if (
                std::same_as<typename Option::option_type, flag> &&
                opt.repeatable) {
                auto const shortest_name =
                    v2_dtl::first_short_name(opt.names_array, strings);
                auto const trimmed_name =
                    detail::trim_leading_dashes(shortest_name, strings);
                str.append_range(text::as_utf8(shortest_name));
                str += '[';
                str.append_range(text::as_utf8(trimmed_name));
                std::string_view close = "...]";
                str.append_range(text::as_utf8(close));
            } else {
                auto const shortest_name =
                    v2_dtl::first_short_name(opt.names_array, strings);
                str.append_range(text::as_utf8(shortest_name));
                str += v2_dtl::print_args(
                    detail::trim_leading_dashes(shortest_name, strings),
                    opt,
                    true);
            }

            if (opt.optional && !positional && !for_post_synopsis)
                str += ']';

            return v2_dtl::print_option_final(
                first_column, current_width, max_width, std::move(str));
        }

        inline std::tuple<std::string, int>
        print_prog_and_commands(std::string_view prog)
        {
            std::tuple<std::string, int> retval;
            auto & [str, width] = retval;
            str.assign_range(text::as_utf8(prog));
            width = detail::estimated_width(prog);
            return retval;
        }

        template<typename Options>
        inline std::string print_help_synopsis(
            Options const & options,
            customizable_strings const & strings,
            std::string_view prog,
            std::string_view prog_desc,
            bool help_specified)
        {
            std::string retval;
            retval.append_range(text::as_utf8(strings.usage_text));
            retval += ' ';

            int const usage_colon_width =
                detail::estimated_width(strings.usage_text);
            auto const [prog_str, prog_width] =
                v2_dtl::print_prog_and_commands(prog);
            retval += prog_str;

            int first_column = usage_colon_width + 1 + prog_width;
            if (detail::max_col_width / 2 < first_column)
                first_column = usage_colon_width;

            int current_width = first_column;

            auto print_opt = [&](auto const & opt) {
                auto [str, width] = v2_dtl::print_option(
                    strings, opt, first_column, current_width);
                retval += str;
                current_width = width;
            };

            if (!help_specified)
                print_opt(v2_dtl::default_help(strings));

            template for (auto const & option: options) {
                print_opt(option);
            }

            if (prog_desc.empty()) {
                retval += '\n';
            } else {
                retval += "\n\n";
                retval.append_range(text::as_utf8(prog_desc));
                retval += '\n';
            }

            return retval;
        }

        template<typename Options>
        std::optional<std::span<char const * const>>
        help_option_names(Options const & options)
        {
            std::optional<std::span<char const * const>> retval;
            template for (auto const & o : options)
            {
                retval.emplace(o.names_array);
                break;
            }
            return retval;
        }

        template<typename Options>
        bool no_response_file_option(Options const & options)
        {
            template for (auto const & [option, name, _] : options)
            {
#if BARRY_LOOK_HERE
                // Not sure why this does not work, when the code below has
                // the same semantics.
                if constexpr (
                    remove_cvref(type_of(^^option)) == ^^response_file) {
                    return false;
                }
#else
                if constexpr (std::same_as<
                                  std::remove_cvref_t<decltype(option)>,
                                  response_file>) {
                    return false;
                }
#endif
            }
            return true;
        }

        inline std::string
        print_wrapped_column(std::string_view str, int min_column)
        {
            std::string retval;

            bool need_newline = false;
            for (auto range : text::bidirectional_subranges(
                     text::as_utf32(str),
                     detail::max_col_width - min_column,
                     [](auto first, auto last) {
                         return detail::estimated_width(text::as_utf32(
                             std::ranges::subrange(first, last)));
                     })) {
                if (need_newline) {
                    retval += '\n';
                    retval.append(min_column, ' ');
                    need_newline = false;
                }
                retval.append_range(text::as_utf32(range));
                if (range.allowed_break())
                    need_newline = true;
            }

            return retval;
        }

        inline std::string print_options_and_descs(
            detail::printed_section_vec const & names_and_descs,
            int description_column)
        {
            std::string retval;

            for (auto const & name_and_desc : names_and_descs) {
                retval.append_range(text::as_utf8(name_and_desc.printed_names));
                int const limit =
                    description_column - detail::min_help_column_gap;
                int const needed_spacing =
                    name_and_desc.estimated_width <= limit
                        ? limit - name_and_desc.estimated_width +
                              detail::min_help_column_gap
                        : description_column;
                if (needed_spacing == description_column)
                    retval += '\n';
                retval.append(needed_spacing, ' ');
                retval += v2_dtl::print_wrapped_column(
                    name_and_desc.desc, description_column);
                retval += '\n';
            }

            return retval;
        }

        // TODO: honor groups
        template<wrapped_option Option>
        void print_post_synopsis_option(
            std::string_view argv0,
            customizable_strings const & strings,
            Option const & option,
            bool print_commands,
            detail::all_printed_sections & printed_sections,
            int & max_option_length,
            bool & commands_printed)
        {
            auto process_single_opt = [&](auto const & curr_opt,
                                          auto const & parent_opt,
                                          int child_index,
                                          int first_column) {
#if 0
                constexpr bool have_parent = !std::is_same_v<
                    std::remove_cvref_t<decltype(parent_opt)>,
                    no_value>;
#endif

                detail::printed_section_vec * vec_ptr =
                    v2_dtl::is_positional(curr_opt.option, strings)
                        ? &printed_sections[0].second
                        : &printed_sections[1].second;
                detail::printed_section_vec & vec = *vec_ptr;

                auto [names_str, width] = v2_dtl::print_option(
                    strings,
                    curr_opt,
                    first_column,
                    0,
                    INT_MAX,
                    true);
                std::string desc_str(curr_opt.option.help_text);

                vec.emplace_back(
                    std::move(names_str), std::move(desc_str), width);
                max_option_length = (std::max)(max_option_length, width);
            };

            process_single_opt(option, no_value{}, 0, 0);
        }

        template<typename Options>
        std::string print_help_post_synopsis(
            Options const & options,
            std::string_view argv0,
            customizable_strings const & strings,
            bool help_specified)
        {
            std::string retval;

            bool commands_printed = false;
            int max_option_length = 0;
            detail::all_printed_sections printed_sections(2);

            if (!help_specified) {
                v2_dtl::print_post_synopsis_option(
                    argv0,
                    strings,
                    v2_dtl::default_help(strings),
                    true,
                    printed_sections,
                    max_option_length,
                    commands_printed);
            }

            template for (auto const & option : options)
            {
                v2_dtl::print_post_synopsis_option(
                    argv0,
                    strings,
                    option,
                    true,
                    printed_sections,
                    max_option_length,
                    commands_printed);
            }

            // max_option_length includes a 2-space initial sequence, which
            // acts as an indent.
            int const description_column = (std::min)(
                max_option_length + detail::min_help_column_gap,
                detail::max_option_col_width);

            if (commands_printed) {
                detail::printed_section_vec & printed_commands =
                    printed_sections[2].second;
                retval += '\n';
                retval.append_range(
                    text::as_utf8(strings.commands_section_text));
                retval += '\n';
                retval += v2_dtl::print_options_and_descs(
                    printed_commands, description_column);
            } else {
                detail::printed_section_vec & printed_positionals =
                    printed_sections[0].second;
                if (!printed_positionals.empty()) {
                    retval += '\n';
                    retval.append_range(
                        text::as_utf8(strings.positional_section_text));
                    retval += '\n';
                    retval += v2_dtl::print_options_and_descs(
                        printed_positionals, description_column);
                }

                detail::printed_section_vec & printed_arguments =
                    printed_sections[1].second;
                if (!printed_arguments.empty()) {
                    retval += '\n';
                    retval.append_range(
                        text::as_utf8(strings.optional_section_text));
                    retval += '\n';
                    retval += v2_dtl::print_options_and_descs(
                        printed_arguments, description_column);
                }
            }

            // Prints either groups of options or groups of commands.
            for (auto const & [name_and_desc, printed_opts] :
                 std::ranges::drop_view{printed_sections, 2}) {
                if (name_and_desc == detail::cmd_sec_name)
                    continue;
                retval += '\n';
                retval += name_and_desc;
                retval += '\n';
                retval += v2_dtl::print_options_and_descs(
                    printed_opts, description_column);
            }

            if (commands_printed) {
                auto const help = v2_dtl::help_option_names(options);
                retval += v2_dtl::print_placeholder_string(
                    strings.command_help_note,
                    true,
                    argv0,
                    help ? *help->begin()
                         : detail::first_short_name(
                               strings.default_help_names, strings));
            } else if (
                !strings.response_file_note.empty() &&
                v2_dtl::no_response_file_option(options)) {
                retval += '\n';
                retval.append_range(text::as_utf8(strings.response_file_note));
                retval += '\n';
            }

            if (!strings.epilog.empty()) {
                retval += '\n';
                retval.append_range(text::as_utf8(strings.epilog));
                retval += '\n';
            }

            return retval;
        }

        inline std::string_view without_prefix(
            std::string_view str, customizable_strings const & strings)
        {
            if (detail::transcoded_starts_with(
                    str, strings.short_option_prefix)) {
                return str.substr(strings.short_option_prefix.size());
            }
            if (detail::transcoded_starts_with(str, strings.long_option_prefix))
                return str.substr(strings.long_option_prefix.size());
            return str;
        }

        template<char Sep>
        constexpr std::string
        separate_identifier_subparts_with(std::string_view str)
        {
            static_assert(Sep == '_' || Sep == '-');

            constexpr char other_sep = Sep == '-' ? '_' : '-';

            if (text::is_lower(str | text::as_utf32) &&
                !std::ranges::contains(str, other_sep)) {
                return std::string{str};
            }

            std::string retval;

            // Word-break based on underscores, dashes, and lower -> upper
            // transitions, to detect subparts of snake_case, kabob-case, and
            // camelCase/PascalCase.
            auto const identifier_break =
                [](char32_t, char32_t prev, char32_t curr, char32_t, char32_t) {
                    if ((prev == '_') != (curr == '_'))
                        return true;
                    if ((prev == '-') != (curr == '-'))
                        return true;
                    if (text::is_lower(&prev, &prev + 1) &&
                        text::is_upper(&curr, &curr + 1)) {
                        return true;
                    }
                    return false;
                };

            for (auto range : text::words(
                     str | text::as_utf32, text::word_prop, identifier_break)) {
                if (std::ranges::contains(range, other_sep)) {
                    for (char32_t cp : range) {
                        if (cp == other_sep) {
                            retval += Sep;
                        } else {
                            retval.append_range(
                                std::ranges::subrange(&cp, &cp + 1) |
                                text::as_utf8);
                        }
                    }
                } else {
                    retval.append_range(range);
                }
            }

            return retval;
        }

        constexpr std::string to_snake_case(std::string_view str)
        {
            std::string retval;
            std::string separated =
                v2_dtl::separate_identifier_subparts_with<'_'>(str);
            text::to_lower(
                text::as_utf32(separated),
                text::from_utf32_back_inserter(retval));
            return retval;
        }

        constexpr std::string to_scream_snake_case(std::string_view str)
        {
            std::string retval;
            std::string separated =
                v2_dtl::separate_identifier_subparts_with<'_'>(str);
            text::to_upper(
                text::as_utf32(separated),
                text::from_utf32_back_inserter(retval));
            return retval;
        }

        constexpr std::string to_kabob_case(std::string_view str)
        {
            std::string retval;
            std::string separated =
                v2_dtl::separate_identifier_subparts_with<'-'>(str);
            text::to_lower(
                text::as_utf32(separated),
                text::from_utf32_back_inserter(retval));
            return retval;
        }

        template<typename T, typename U>
        bool transcoding_compare(T const & t, U const & u)
        {
            return std::ranges::equal(t | text::as_utf32, u | text::as_utf32);
        }

        // TODO: -> std::inplace_vector
        using commands_seen_vec =
            boost::container::static_vector<std::string_view, 16>;

        // TODO: Remove validation code; leave it a s a separate commit in
        // case we want to restore it.

        // TODO: In cli_t, ensure that positionals (other than remainder) take
        // at least one arg.
 
        // TODO: In cli_t, ensure that positionals (other than remainder) take
        // a fixed number of args.
       template<
            typename Struct,
            typename Parsers,
            typename ArgsIter,
            typename FailFn>
        void parse_positional_into(
            Struct & s,
            Parsers const & parsers,
            ArgsIter & first,
            ArgsIter last,
            int args,
            FailFn && fail)
        {
            if (first == last)
                return;

            // TODO std::string bar = parsers;
            auto const & [_, parser] = parsers;

            auto min_reps = args;
            auto max_reps = args;
            if (min_reps < 0)
                min_reps = min_reps == one_or_more ? 1 : 0;
            if (max_reps < 0)
                max_reps = max_reps == zero_or_one ? 1 : INT_MAX;

            int reps = 0;
            if (!parser::parse(*first, parser))
                fail(detail::parse_option_error::cannot_parse_arg, *first);
            ++reps;
            ++first;

            detail::parse_option_error error = detail::parse_option_error::none;
            for (; reps < max_reps && first != last; ++reps, ++first) {
                if (!parser::parse(*first, parser)) {
                    error = detail::parse_option_error::cannot_parse_arg;
                    break;
                }
            }

            if (min_reps <= reps && reps <= max_reps)
                return;

            if (reps < max_reps && error != detail::parse_option_error::none) {
                fail(
                    detail::parse_option_error::cannot_parse_arg,
                    first == last ? std::string_view{} : *first);
            }

            fail(detail::parse_option_error::wrong_number_of_args);
        }

        template<
            typename Struct,
            typename Parsers,
            typename ArgsIter,
            size_t NumExclGroups,
            typename FailFn>
        detail::parse_option_result parse_option_into(
            Struct & s,
            Parsers const & parsers,
            ArgsIter & first,
            ArgsIter last,
            int args,
            std::array<std::string_view, NumExclGroups> & exclusives_seen,
            FailFn && fail)
        {
            if (first == last)
                return {};

            // TODO: std::string token; token.assign_range((*first) | text::as_utf8);
            // then use that token to do matching.  Same in parse_positional_into above.

            // TODO

            return {};
        }

        template<typename Struct>
        struct parser_globals
        {
            Struct * s = nullptr;
            customizable_strings const * strings = nullptr;
            int successful_option_parser = -1;
            int chars_consumed = 0;
        };

        // About these name parsers: they look weird, because they are.  To
        // parse names of short- and long-prefixed nonpositional options, we
        // need to know the short and long option prefixes from
        // customizable_strings.  Those are not always available as
        // compile-time constants.  Let's say here that they are "-" and "--",
        // repectively.  So, we want parsers that can parse lit("-") >> ("a" |
        // "b" | "c" | ...), where "a", "b", etc., are all the possible short
        // options names, and lit("-"-) >> ("aaa" | "bbb" | "ccc" | ...),
        // where "aaa", "bbb", etc., are all the possible long options names.
        // To pull this off, we need to get the short and long prefixes as
        // runtime values, and then parse using those strings.  Since we
        // cannot write that at compile time, we return an epsilon parser that
        // takes the entire input (a single token from the CL), and parses
        // that, at runtime.  That's what's happening in the `parse` semantic
        // actions below.

        enum struct prefix { short_, long_ };

        template<prefix Prefix>
        constexpr auto name_prefix_parser()
        {
            auto const parse = [](auto & ctx) {
                auto const & strings = _globals(ctx).strings;
                auto const prefix = Prefix == prefix::short_
                                        ? strings.short_option_prefix
                                        : strings.long_option_prefix;
                auto const action = [&, size = prefix.size()](auto & ctx) {
                    _globals(ctx).chars_consumed = size;
                };
                auto const name_p = parser::with_globals(
                    parser::lit(prefix)[action], _globals(ctx));

                if (!parser::parse(_begin(ctx), _end(ctx), name_p))
                    _pass(ctx) = false;
            };

            return parser::eps[parse];
        }

        template<prefix Prefix, int I, char const * Name>
        constexpr auto single_name_parser()
        {
            auto const parse = [](auto & ctx) {
                auto const & strings = *_globals(ctx).strings;
                bool const is_short = detail::transcoded_starts_with(
                    Name, strings.short_option_prefix);
                if (is_short != (Prefix == prefix::short_)) {
                    _pass(ctx) = false;
                    return;
                }

                auto const rest = detail::trim_leading_dashes(Name, strings);
                auto const action = [&, size = rest.size()](auto & ctx) {
                    _globals(ctx).successful_option_parser = I;
                    _globals(ctx).chars_consumed += size;
                };
                auto const name_p = parser::with_globals(
                    parser::lit(rest)[action], _globals(ctx));

                if (!parser::parse(_begin(ctx), _end(ctx), name_p))
                    _pass(ctx) = false;
            };

            return parser::eps[parse];
        }

        template<
            int NumExclGroups,
            typename Struct,
            typename Options,
            typename Commands,
            typename OptParsers,
            typename ShortParser,
            typename ShortNoPrefixParser,
            typename LongParser,
            typename ArgsIter,
            typename PrintHelpFn>
        detail::parse_option_result parse_options_into(
            Struct & s,
            Options const & options,
            Commands const & commands,
            OptParsers const & opt_parsers,
            ShortParser const & short_p,
            ShortNoPrefixParser const & short_no_prefix_p,
            LongParser const & long_p,
            parser_globals<Struct> & globals,
            customizable_strings const & strings,
            bool deserializing,
            std::string_view argv0,
            std::string_view program_desc,
            ArgsIter & first,
            ArgsIter last,
            bool skip_first,
            commands_seen_vec & commands_seen,
            std::ostream & os,
            PrintHelpFn && print_help)
        {
            constexpr int unseen_positional = -1;
            constexpr int seen_positional = -2;

            if (skip_first)
                ++first;

            auto const fail = [&](detail::parse_option_error error,
                                  std::string_view cl_arg_or_opt_name = {},
                                  std::string_view opt_name = {}) {
                os << v2_dtl::print_parse_error(
                          strings, error, cl_arg_or_opt_name, opt_name)
                   << '\n';
                print_help();
                std::exit(1);
            };

            constexpr int num_options = std::tuple_size_v<Options>;
            constexpr auto options_indices =
                std::make_index_sequence<num_options>{};
            auto const initial_num_commands_seen = commands_seen.size();

            std::array<std::string_view, NumExclGroups> exclusives_seen = {};
            std::array<int, num_options> options_seen = {};
            int num_positionals = 0;
            int positionals_seen = 0;
            remainder const * remainder_opt = nullptr;
            version const * version_opt = nullptr;
            std::span<char const *> version_names;
            std::string_view version_str;
            help const * help_opt = nullptr;
            response_file const * response_file_opt = nullptr;
            std::span<char const *> response_file_names;

            template for (auto it = options_seen.begin();
                          auto const & o : options)
            {
                if (!o.optional) {
                    ++num_positionals;
                    *it = unseen_positional;
                }
                ++it;
                if constexpr (requires { remainder_opt = &o.option; }) {
                    remainder_opt = &o.option;
                    version_str = s.*o.member_ptr;
                } else if constexpr (requires { version_opt = &o.option; }) {
                    version_opt = &o.option;
                    version_names = std::span<char const *>(o.names_array);
                } else if constexpr (requires { help_opt = &o.option; }) {
                    help_opt = &o.option;
                } else if constexpr (
                    requires { response_file_opt = &o.option; }) {
                    response_file_opt = &o.option;
                    response_file_names =
                        std::span<char const *>(o.names_array);
                }
            }

            auto const implicit_help = v2_dtl::default_help(strings);
            if (!help_opt)
                help_opt = &implicit_help.option;

            auto const found_in_command_line = [](auto f, auto l, auto names) {
                auto const it =
                    std::find_if(f, l, [&](auto x) {
                        auto const token = std::string_view(x) | text::as_utf32;
                        return std::ranges::find_if(names, [&](auto y) {
                                   auto const name =
                                       std::string_view(y) | text::as_utf32;
                                   return std::ranges::equal(name, token);
                               }) != names.end();
                    });
                return it != l;
            };

            // early-out when help flag is indicated
            {
                auto const names = detail::names_view(help_opt->names);
                if (found_in_command_line(first, last, names)) {
                    print_help();
                    std::exit(0);
                }
            }
            // early-out when version flag is indicated
            if (version_opt) {
                if (found_in_command_line(first, last, version_names)) {
                    os << (version_str | text::as_utf8) << "\n";
                    std::exit(0);
                }
            }

            auto process_response_file = [&](std::string_view filename) {
                auto const arg_utf8 = filename | text::as_utf8;
                std::string arg(
                    std::from_range,
                    arg_utf8 |
                        std::views::drop(std::ranges::distance(
                            strings.response_file_prefix | text::as_utf8)));

                std::ifstream ifs(arg);
                ifs.unsetf(ifs.skipws);

                detail::response_file_arg_view file_args(ifs);
                auto file_first = file_args.begin();
                auto const file_last = file_args.end();

                v2_dtl::parse_options_into<NumExclGroups>(
                    s,
                    options,
                    commands,
                    opt_parsers,
                    short_p,
                    short_no_prefix_p,
                    long_p,
                    globals,
                    strings,
                    true,
                    argv0,
                    program_desc,
                    file_first,
                    file_last,
                    false,
                    commands_seen,
                    os,
                    print_help);
            };

            auto const validate_and_use_response_file =
                [&](std::string_view filename) {
                    validation_result const validation =
                        v2_dtl::validate_response_file(filename, strings);
                    if (!validation.valid) {
                        os << text::as_utf8(validation.error) << '\n';
                        print_help();
                        std::exit(1);
                    }
                    process_response_file(filename);
                };

            auto const next_unseen_positional = [&] {
                template for (int i = -1; auto const & o : options)
                {
                    ++i;
                    if (options_seen[i] == unseen_positional)
                        return std::string_view{o.names_array[0]};
                }
                return std::string_view{};
            };

            bool command_processed = false;
            while (first != last) {
                std::string_view const token = *first;
                ++first;

                // token names a response file
                if (!strings.response_file_note.empty() &&
                    !strings.response_file_prefix.empty() &&
                    detail::transcoded_starts_with(
                        token, strings.response_file_prefix)) {
                    auto const filename =
                        token.substr(strings.response_file_prefix.size());
                    validate_and_use_response_file(filename);
                    continue;
                } else if (
                    first != last && response_file_opt &&
                    found_in_command_line(
                        first, std::ranges::next(first), response_file_names)) {
                    auto const filename = *first;
                    ++first;
                    validate_and_use_response_file(filename);
                    continue;
                }

                // token is a command
                template for (auto const & command : commands) {
#if BARRY_LOOK_HERE // ICE
                    if (v2_dtl::transcoding_compare(token, command.option.name)) {
                        auto * command_struct =
                            (s.*command.member_ptr)
                                .template emplace<
                                    decltype(command)::member_type>();
                        using cmd_struct_t =
                            std::remove_cvref_t<decltype(*command_struct)>;
                        if (positionals_seen < num_positionals) {
                            fail(
                                detail::parse_option_error::
                                    command_before_positional,
                                token,
                                next_unseen_positional());
                        }
                        auto cmd_short_no_prefix_p =
                            cmd_struct_t::__get_short_prefix_parser();
                        auto cmd_short_p =
                            v2_dtl::name_prefix_parser<prefix::short_>() >>
                            cmd_short_no_prefix_p;
                        auto cmd_long_p =
                            v2_dtl::name_prefix_parser<prefix::long_>() >>
                            cmd_struct_t::__get_long_prefix_parser();

                        auto const result = v2_dtl::parse_options_into<
                            cmd_struct_t::__exclusive_groups>(
                            *command_struct,
                            cmd_struct_t::__get_options(),
                            cmd_struct_t::__get_commands(),
                            cmd_struct_t::__get_parsers(),
                            cmd_short_p,
                            cmd_short_no_prefix_p,
                            cmd_long_p,
                            globals,
                            strings,
                            deserializing,
                            argv0,
                            program_desc,
                            first,
                            last,
                            false,
                            commands_seen,
                            os,
                            print_help);
                        if (result.error != detail::parse_option_error::none)
                            return result;
                        commands_seen.push_back(token);
                        command_processed = true;
                        break;
                    }
#endif
                }
                if (command_processed)
                    continue;

                bool const short_prefix = detail::transcoded_starts_with(
                    token, strings.short_option_prefix);
                bool const long_prefix = detail::transcoded_starts_with(
                    token, strings.short_option_prefix);

                // token is a typical option
                bool option_handled = false;
                template for (constexpr auto i : options_indices)
                {
                    // skip positionals
                    if (options_seen[i] < 0)
                        continue;

                    auto const & o = std::get<i>(options);
                    int const args = v2_dtl::args(o.option);
                    auto const result = v2_dtl::parse_option_into(
                        s,
                        std::get<i>(opt_parsers),
                        first,
                        last,
                        args,
                        exclusives_seen,
                        fail);
                    if (result.next ==
                        detail::parse_option_result::match_keep_parsing) {
                        using wrapper_type = std::remove_cvref_t<decltype(o)>;
                        using option_type = typename wrapper_type::option_type;
                        if (!o.repeatable) {
                            if (0 < options_seen[i]) {
                                fail(
                                    detail::parse_option_error::repeated_option,
                                    token);
                            }
                        }
                        ++options_seen[i];
                        option_handled = true;
                        break;
                    }

                    if (option_handled)
                        continue;
                }

                // token is a positional
                if (!short_prefix && !long_prefix) {
                    if (positionals_seen == num_positionals) {
                        fail(
                            detail::parse_option_error::extra_positional,
                            token);
                    }

                    template for (constexpr auto i : options_indices)
                    {
                        if (options_seen[i] == unseen_positional) {
                            int const args =
                                v2_dtl::args(std::get<i>(options).option);
                            v2_dtl::parse_positional_into(
                                s,
                                std::get<i>(opt_parsers),
                                first,
                                last,
                                args,
                                fail);
                            ++positionals_seen;
                            options_seen[i] = seen_positional;
                            break;
                        }
                    }
                }
            }

            // partial sets of positionals are ok when deserializing
            if (positionals_seen < num_positionals && !deserializing) {
                auto it = std::ranges::find(options_seen, unseen_positional);
                int const idx = it - options_seen.begin();
                template for (int i = 0; auto const & o : options) {
                    if (i++ == idx) {
                        auto const name =
                            v2_dtl::print_uppercase(o.names_array[0]);
                        fail(
                            detail::parse_option_error::missing_positional,
                            name);
                    }
                }
            }

            if (remainder_opt && first != last) {
                template for (auto const & o : options) {
                    using wrapper_type = std::remove_cvref_t<decltype(o)>;
                    using option_type = typename wrapper_type::option_type;
                    if constexpr (std::same_as<option_type, remainder>) {
                        using member_type = typename wrapper_type::member_type;
                        member_type & member = s.*o.member_ptr;
                        if constexpr (std::same_as<member_type, std::string>) {
                            for (bool initial = true; first != last; ++first) {
                                if (!initial)
                                    member += ' ';
                                member += *first;
                                initial = false;
                            }
                        } else if constexpr (sequence_container<member_type>) {
                            for (; first != last; ++first) {
                                member.emplace_back(*first);
                            }
                        }
                    }
                }
            }

            if (std::tuple_size<Commands>{} && !command_processed &&
                !deserializing) {
                fail(detail::parse_option_error::expected_command);
            }

            // if the top-level call has left over args, that's an error
            if (first != last && !initial_num_commands_seen && !deserializing)
                fail(detail::parse_option_error::unknown_arg, *first);

            return {
                detail::parse_option_result::match_keep_parsing,
                detail::parse_option_error::none};
        }

        struct mutex_group_tracking
        {
            consteval mutex_group_tracking() = default;
            consteval mutex_group_tracking(
                std::meta::info member, mutex_group mg) :
                members(mg.other_members.size() + 1)
            {
                members.front().first = std::string(identifier_of(member));
                members.front().second = member;
                members.resize(mg.other_members.size() + 1);
                std::ranges::transform(
                    mg.other_members, members.begin() + 1, [](auto & name) {
                        return std::pair(std::move(name), std::meta::info());
                    });
                std::ranges::sort(
                    members,
                    std::ranges::less{},
                    &std::pair<std::string, std::meta::info>::first);
            }
            std::vector<std::pair<std::string, std::meta::info>> members;
        };

        template<auto Option>
        constexpr char const * get_names()
        {
            return Option.names;
        }
        using get_names_type = char const * (*)();

        template<auto Option>
        constexpr int get_args()
        {
            return v2_dtl::args(Option);
        }
        using get_args_type = int (*)();

        template<auto Option>
        constexpr bool get_repeatable()
        {
            return v2_dtl::repeatable(Option);
        }
        using get_repeatable_type = bool (*)();

        template<typename Struct, typename T, auto MemberPtr>
        constexpr auto action_for_arg()
        {
            return [](auto & ctx) {
                Struct * s = _globals(ctx).s;
                T & member = s->*MemberPtr;
                if constexpr (sequence_container<T>)
                    member.emplace_back(std::move(_attr(ctx)));
                else
                    member = std::move(_attr(ctx));
            };
        }

        inline parser::rule<struct string_parser, std::string> const s_rule =
            "string";
        inline auto const s_rule_def = parser::string_view[*parser::char_];
        inline parser::rule<struct string_view_parser, std::string_view> const
            sv_rule = "string_view";
        inline auto const sv_rule_def = parser::string_view[*parser::char_];
        BOOST_PARSER_DEFINE_RULES(s_rule, sv_rule);

        template<typename Struct, typename T, auto MemberPtr>
        constexpr auto parser_for_arg_impl()
        {
            auto action = v2_dtl::action_for_arg<Struct, T, MemberPtr>();
            if constexpr (detail::is_optional<T>::value) {
                return v2_dtl::parser_for_arg_impl<
                    Struct,
                    typename T::value_type,
                    MemberPtr>();
            } else if constexpr (std::is_same_v<T, std::string>) {
                return s_rule[action];
            } else if constexpr (std::is_same_v<T, bool>) {
                return parser::parser_interface<parser::bool_parser>{}[action];
            } else if constexpr (std::is_floating_point_v<T>) {
                return parser::parser_interface<
                    parser::float_parser<T>>{}[action];
            } else if constexpr (std::is_unsigned_v<T>) {
                return parser::parser_interface<
                    parser::uint_parser<T>>{}[action];
            } else if constexpr (std::is_signed_v<T>) {
                return parser::parser_interface<
                    parser::int_parser<T>>{}[action];
            } else if constexpr (sequence_container<T>) {
                return v2_dtl::parser_for_arg_impl<
                    Struct,
                    std::ranges::range_value_t<T>,
                    MemberPtr>();
            } else {
                // TODO: Try to use some user-customizable way to get a parser
                // here, if available, otherwise, use the string_view parser
                // below.
                return sv_rule[action];
            }
        }

        template<typename Struct, typename T, auto MemberPtr>
        constexpr auto parser_for_arg(auto & globals)
        {
            return boost::parser::with_globals(
                v2_dtl::parser_for_arg_impl<Struct, T, MemberPtr>(), globals);
        }
    }

    struct cli_t
    {
        consteval std::meta::token_sequence
        inject_members(std::meta::info top_struct) const
        {
            // clang-format off
            auto commands_tokens = std::meta::list_builder(^^{ , });
            auto groups_tokens = std::meta::list_builder(^^{ , });
            auto options_tokens = std::meta::list_builder(^^{ , });

            auto short_prefix_parser_tokens = std::meta::list_builder(^^{ | });
            auto long_prefix_parser_tokens = std::meta::list_builder(^^{ | });
            auto parsers_tokens = std::meta::list_builder(^^{ , });

            auto parse_tokens = ^^{
                public:

                template<typename Args>
                void __parse(
                    Args && args, std::string_view program_desc, std::ostream & os,
                    boost::program_options_2::customizable_strings const & strings,
                    boost::program_options_2::v2_dtl::commands_seen_vec & commands_seen) {
                    namespace po2 = boost::program_options_2;

                    constexpr auto options = __get_options();
                    constexpr auto commands = __get_commands();
                    auto parsers = __get_parsers();
                    auto short_no_prefix_p = __get_short_prefix_parser();
                    auto short_p =
                        po2::v2_dtl::name_prefix_parser<po2::v2_dtl::prefix::short_>() >>
                        short_no_prefix_p;
                    auto long_p =
                        po2::v2_dtl::name_prefix_parser<po2::v2_dtl::prefix::long_>() >>
                        __get_long_prefix_parser();

                    auto first = args.begin();
                    auto const last = args.end();

                    // This dance is here to support the case where the values
                    // returned by args are temporaries -- args may have an
                    // underlying proxy iterator.
                    std::string argv0_str;
                    argv0_str.assign_range(*first);
                    std::string_view argv0 = argv0_str;

                    __parser_globals = {};
                    __parser_globals.s = this;
                    __parser_globals.strings = &strings;

                    po2::v2_dtl::parse_options_into<__exclusive_groups>(
                        *this,
                        options,
                        commands,
                        parsers,
                        short_p,
                        short_no_prefix_p,
                        long_p,
                        __parser_globals,
                        strings,
                        false,
                        argv0,
                        program_desc,
                        first,
                        last,
                        true,
                        commands_seen,
                        os,
                        [&, this]() {
                            __print_help_string(
                                strings, os, argv0, program_desc, commands_seen);
                        });

                    __parser_globals = {};
                }
            };
            auto data_member_tokens = ^^{};
            auto print_help_tokens = ^^{
                void __print_help_string(
                    boost::program_options_2::customizable_strings const & strings,
                    std::ostream & os, std::string_view argv0, std::string_view desc,
                    boost::program_options_2::v2_dtl::commands_seen_vec & commands_seen) {
                    constexpr auto options = __get_options();
                    namespace po2 = boost::program_options_2;

                    std::string str;
                    str += po2::v2_dtl::print_help_synopsis(
                        options,
                        strings,
                        po2::detail::program_name(argv0),
                        desc,
                        __help_specified);
                    str += po2::v2_dtl::print_help_post_synopsis(
                        options, argv0, strings, __help_specified);
                    for (auto const & range : boost::text::bidirectional_subranges(
                             boost::text::as_utf32(str))) {
                        os << boost::text::as_utf32(range);
                    }
                }
            };
            auto print_response_file_tokens = ^^{};
            auto print_json_response_file_tokens = ^^{};
            // clang-format on

            auto const top_annotations = std::meta::annotations_of_with_type(
                top_struct, ^^v2_dtl::command);
            if (!top_annotations.empty()) {
                BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(
                    "The top-level command line argument struct cannot be a "
                    "command.");
            }

            int num_commands = 0;
            int num_groups = 0;
            bool help_specified = false;
            int current_group = -1;
            std::vector<v2_dtl::mutex_group_tracking> excl_groups;

            auto const apply_to_excl_groups =
                [&excl_groups](std::meta::info m) {
                    for (auto & g : excl_groups) {
                        auto const m_name = identifier_of(m);
                        auto const it = std::ranges::lower_bound(
                            g.members,
                            m_name,
                            std::ranges::less{},
                            &std::pair<std::string, std::meta::info>::first);
                        if (it != g.members.end() && it->first == m_name)
                            it->second = m;
                    }
                };

            auto const members = std::meta::nonstatic_data_members_of(
                top_struct, std::meta::access_context::current());
            for (std::meta::info m : members) {
                auto const m_type = type_of(m);
                auto const has_init = has_default_member_initializer(m);
                // clang-format off
                auto optional =
                    v2_dtl::is_optional(type_of(m)) ||
                    v2_dtl::satisfies(^^v2_dtl::sequence_container, {type_of(m)});

                auto const make_excl_group_tokens =
                    [](std::vector<int> const & excl_groups) {
                        auto values = std::meta::list_builder(^^{ , });
                        for (int i : excl_groups) {
                            values += ^^{ $i };
                        }
                        return ^^{
                            std::array<int, ${excl_groups.size()}>{$values}
                        };
                    };

                auto const make_name_array_tokens =
                    [&](std::string_view names, std::vector<char const*> & names_vec) {
                        auto const view = detail::names_view(names);
                        auto num_names = std::ranges::distance(view);
                        if (num_names == 0) {
                            num_names = 1;
                            names = identifier_of(m);
                        }
                        auto values = std::meta::list_builder(^^{ , });
                        if (num_names == 1) {
                            std::string rewrite;
                            if (optional)
                                rewrite = v2_dtl::to_kabob_case(names);
                            else
                                rewrite = v2_dtl::print_uppercase(names);
                            char const * str = v2_dtl::to_static_string(rewrite);
                            names_vec.push_back(str);
                            values += ^^{ $str };
                        } else {
                            for (auto name : view) {
                                char const * str = nullptr;
                                if (name.empty()) {
                                    std::string const as_kabob =
                                        v2_dtl::to_kabob_case(identifier_of(m));
                                    str = v2_dtl::to_static_string(as_kabob);
                                } else {
                                    str = v2_dtl::to_static_string(std::string_view(name));
                                }
                                names_vec.push_back(str);
                                values += ^^{ $str };
                            }
                        }
                        return ^^{
                            std::array<char const *, $num_names>{$values}
                        };
                    };

                int option_idx = -1;
                auto const add_option = [&](auto a, std::vector<int> const & excl_groups) {
                    ++option_idx;

                    auto const excls = make_excl_group_tokens(excl_groups);
                    auto const get_names = extract<v2_dtl::get_names_type>(
                        substitute(^^v2_dtl::get_names, {constant_of(a)}));
                    std::string_view names = get_names();
                    std::vector<char const*> names_vec;
                    auto const name_array = make_name_array_tokens(names, names_vec);

                    // wrapped option
                    auto const get_repeatable = extract<v2_dtl::get_repeatable_type>(
                        substitute(^^v2_dtl::get_repeatable, {constant_of(a)}));
                    int const repeatable = get_repeatable();
                    options_tokens += ^^{
                        po2::v2_dtl::option_wrapper<
                            ${type_of(a)}, $m_type,
                            & $top_struct :: ${std::meta::id(identifier_of(m))},
                            $optional, $has_init, $repeatable, $name_array, $excls>{
                            ${constant_of(a)},
                            ${std::meta::str_lit(identifier_of(m))},
                            $current_group}
                    };

                    // components of long and short name parsers, plus name+arg parser
                    auto curr_short_prefix_parser_tokens =
                        std::meta::list_builder(^^{ | });
                    if (optional) {
                        for (auto name : names_vec) {
                            curr_short_prefix_parser_tokens += ^^{
                                po2::v2_dtl::single_name_parser<
                                    po2::v2_dtl::prefix::short_, $option_idx, $name>()
                            };
                            long_prefix_parser_tokens += ^^{
                                po2::v2_dtl::single_name_parser<
                                    po2::v2_dtl::prefix::long_, $option_idx, $name>()
                            };
                        }
                        short_prefix_parser_tokens += ^^{
                            $curr_short_prefix_parser_tokens
                        };
                    } else {
                        curr_short_prefix_parser_tokens += ^^{ boost::parser::eps };
                    }

                    auto const get_args = extract<v2_dtl::get_args_type>(
                        substitute(^^v2_dtl::get_args, {constant_of(a)}));
                    int const args = get_args();
                    if (args) {
                        parsers_tokens += ^^{
                            std::tuple(
                                $curr_short_prefix_parser_tokens,
                                po2::v2_dtl::parser_for_arg<
                                    $top_struct, $m_type,
                                    & $top_struct :: ${std::meta::id(identifier_of(m))}>(
                                    __parser_globals))
                        };
                    } else {
                        parsers_tokens += ^^{
                            std::tuple(
                                $curr_short_prefix_parser_tokens, boost::parser::eps)
                        };
                    }
                };
                // clang-format on

                std::string primary_annotation;
                auto const set_primary_annotation = [&](std::string name) {
                    if (!primary_annotation.empty()) {
                        char const * msg = v2_dtl::to_static_string(
                            identifier_of(top_struct),
                            ": Multiple primary annotations (at least '",
                            primary_annotation,
                            "' and '",
                            name,
                            "') found for member '",
                            identifier_of(m),
                            "'.");
                        BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                    }
                    primary_annotation = std::move(name);
                };

                apply_to_excl_groups(m);
                std::vector<int> m_exclusive_groups;
                for (auto && [i, g] : excl_groups | std::views::enumerate) {
                    auto const m_name = identifier_of(m);
                    auto const it = std::ranges::lower_bound(
                        g.members,
                        m_name,
                        std::ranges::less{},
                        &std::pair<std::string, std::meta::info>::first);
                    if (it != g.members.end() && it->first == m_name)
                        m_exclusive_groups.push_back(i);
                }

                auto const annotations = annotations_of(m);
                for (std::meta::info a : annotations) {
                    if (type_of(a) == ^^v2_dtl::group) {
                        groups_tokens += ^^{ ${constant_of(a)} };
                        current_group = num_groups;
                        ++num_groups;
                        auto const as_group = extract<v2_dtl::group>(a);
                        if (as_group.name == "") {
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(
                                "Group has no name");
                        }
                        if (!primary_annotation.empty()) {
                            char const * msg = v2_dtl::to_static_string(
                                "group(\"",
                                as_group.name,
                                "\") specified after ",
                                primary_annotation,
                                "(...); group() must come first");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
                        std::constexpr_print_str("group()");
                    } else if (type_of(a) == ^^v2_dtl::close_group) {
                        current_group = -1;
                        std::constexpr_print_str("close_group()");
                    } else if (type_of(a) == ^^v2_dtl::mutex_group) {
                        auto as_mutex_group = extract<v2_dtl::mutex_group>(a);
                        excl_groups.emplace_back(m, std::move(as_mutex_group));
                        auto const m_name = identifier_of(m);
                        int const m_name_count = std::ranges::count(
                            excl_groups.back().members,
                            m_name,
                            &std::pair<std::string, std::meta::info>::first);
                        if (1 < m_name_count) {
                            char const * msg = v2_dtl::to_static_string(
                                "mutually_exclusive_with() specified on "
                                "member '",
                                m_name,
                                "', and indicates that is it mutually "
                                "exclusive with itself");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
#if BARRY_LOOK_HERE
                        // This makes the code spuriously ill-formed, because
                        // even though there are no duplicates, nonuniques is
                        // not empty, and thus an error is reported/generated.
                        auto const nonuniques = std::ranges::unique(
                            excl_groups.back().members,
                            std::ranges::less{},
                            &std::pair<std::string, std::meta::info>::first);
                        if (!nonuniques.empty()) {
                            char const * msg = v2_dtl::to_static_string(
                                "mutually_exclusive_with() specified on "
                                "member '",
                                m_name,
                                "' contains duplicates");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
#else
                        auto prev = excl_groups.back().members.begin();
                        auto const l = excl_groups.back().members.end();
                        auto it = prev;
                        if (prev != l)
                            ++it;
                        for (; it != l; ++prev, ++it) {
                            if (prev->first == it->first) {
                                char const * msg = v2_dtl::to_static_string(
                                    "mutually_exclusive_with() specified on "
                                    "member '",
                                    m_name,
                                    "' contains duplicates");
                                BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                            }
                        }
#endif
                    } else if (v2_dtl::is_opt(type_of(a))) {
                        auto const opt_members = std::meta::members_of(
                            type_of(a), std::meta::access_context::current());
                        std::meta::info choice_type = dealias(opt_members[0]);
                        if ((choice_type != ^^no_value) &&
                            !is_assignable_type(m_type, choice_type)) {
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR("TODO");
                        }
                        add_option(a, m_exclusive_groups);
                        set_primary_annotation("opt");
                        std::constexpr_print_str("opt()");
                    } else if (type_of(a) == ^^v2_dtl::flag) {
                        auto const as_flag = extract<v2_dtl::flag>(a);
                        if (as_flag.repeatable && m_type != ^^bool) {
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR("TODO");
                        }
                        if (as_flag.repeatable && !has_init) {
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR("TODO");
                        }
                        if (as_flag.repeatable && !is_integral_type(m_type)) {
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR("TODO");
                        }
                        optional = false;
                        add_option(a, m_exclusive_groups);
                        set_primary_annotation("flag");
                        std::constexpr_print_str("flag()");
                    } else if (type_of(a) == ^^v2_dtl::remainder) {
                        if (!v2_dtl::is_sequence_container<^^std::string>(
                                m_type) &&
                            !v2_dtl::is_sequence_container<^^std::string_view>(
                                m_type) &&
                            (m_type != ^^std::string)) {
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR("TODO");
                        }
                        add_option(a, m_exclusive_groups);
                        set_primary_annotation("remainder");
                        std::constexpr_print_str("remainder()");
                    } else if (type_of(a) == ^^v2_dtl::version) {
                        if ((m_type != ^^std::string) &&
                            (m_type != ^^std::string_view)) {
                            // TODO BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR("TODO");
                        }
                        if (!has_init) {
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR("TODO");
                        }
                        add_option(a, m_exclusive_groups);
                        set_primary_annotation("version");
                        std::constexpr_print_str("version()");
                    } else if (type_of(a) == ^^v2_dtl::help) {
                        auto const help_members =
                            std::meta::nonstatic_data_members_of(
                                a, std::meta::access_context::current());
                        std::meta::info help_string =
                            constant_of(help_members[2]);
                        auto const as_help = extract<v2_dtl::help>(a);
                        if (as_help.help_string) {
                            print_help_tokens = ^^{
                              std::string __help_string(
                                  boost::program_options_2::customizable_strings const &,
                                  std::ostream & os, std::string_view,
                                  std::string_view, bool) {
                                  return $help_string();
                              }
                            };
                        }
                        help_specified = true;
                        add_option(a, m_exclusive_groups);
                        set_primary_annotation("help");
                        std::constexpr_print_str("help()");
                    } else if (type_of(a) == ^^v2_dtl::response_file) {
                        if ((m_type != ^^std::string) &&
                            (m_type != ^^std::string_view) &&
                            (m_type != ^^std::filesystem::path)) {
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR("TODO");
                        }
                        add_option(a, m_exclusive_groups);
                        set_primary_annotation("response_file");
                        std::constexpr_print_str("response_file()");
                    }
                }

                if (v2_dtl::is_variant(type_of(m))) {
                    std::meta::info m_decltype =
                        std::meta::remove_cv(dealias(type_of(m)));
                    const auto alternatives = template_arguments_of(m_decltype);
                    num_commands =
                        std::ranges::count_if(alternatives, [](auto type) {
                            return v2_dtl::is_command_struct(type);
                        });
                    if (num_commands && num_commands < alternatives.size()) {
                        char const * msg = v2_dtl::to_static_string(
                            identifier_of(m),
                            " contains some alternative types that are "
                            "annotated as 'command(...)', and some that are "
                            "not.");
                        BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                    }
                    if (num_commands) {
                        for (auto const type : alternatives) {
                            auto const a = v2_dtl::command_annotation_of(type);
                            commands_tokens += ^^{
                                po2::v2_dtl::option_wrapper<
                                    ${type_of(a)}, $type,
                                    & $top_struct :: ${std::meta::id(identifier_of(m))},
                                    true, false, false, std::array<char const *, 0>{},
                                    std::array<int, 0>{}>{
                                    ${constant_of(a)},
                                    ${std::meta::str_lit(identifier_of(m))},
                                    -1}
                            };
                        }
                    }
                }
            }

            for (auto const & g : excl_groups) {
                for (auto const & [name, info] : g.members) {
                    if (info == std::meta::info()) {
                        char const * msg = v2_dtl::to_static_string(
                            "mutually_exclusive_with(\"",
                            name,
                            "\" refers to a member of ",
                            identifier_of(top_struct),
                            " that does not exist.");
                        BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                    }
                }
            }

            data_member_tokens += ^^{
                static constexpr int __exclusive_groups =
                    ${excl_groups.size()};
                static constexpr bool __help_specified = $help_specified;
                static constexpr std::array<
                    boost::program_options_2::v2_dtl::group,
                    $num_groups> __groups{{ $groups_tokens }};
                boost::program_options_2::v2_dtl::parser_globals<$top_struct>
                    __parser_globals;
            };

            auto get_options_tokens = ^^{
                static constexpr auto __get_options() {
                    namespace po2 = boost::program_options_2;
                    return std::tuple($options_tokens);
                }
            };

            auto get_commands_tokens = ^^{
                static constexpr auto __get_commands() {
                    namespace po2 = boost::program_options_2;
                    return std::tuple($commands_tokens);
                }
            };

            std::meta::token_sequence parser_as_token_seq;

            parser_as_token_seq = short_prefix_parser_tokens;
            if (parser_as_token_seq.empty())
                parser_as_token_seq = ^^{ boost::parser::eps };
            auto get_short_prefix_parser_tokens = ^^{
                static auto __get_short_prefix_parser() {
                    namespace po2 = boost::program_options_2;
                    return $parser_as_token_seq;
                }
            };

            parser_as_token_seq = long_prefix_parser_tokens;
            if (parser_as_token_seq.empty())
                parser_as_token_seq = ^^{ boost::parser::eps };
            auto get_long_prefix_parser_tokens = ^^{
                static auto __get_long_prefix_parser() {
                    namespace po2 = boost::program_options_2;
                    return $parser_as_token_seq;
                }
            };

            auto get_parsers_tokens = ^^{
                auto __get_parsers() {
                    namespace po2 = boost::program_options_2;
                    return std::make_tuple($parsers_tokens);
                }
            };
            // clang-format on

            return data_member_tokens + get_options_tokens +
                   get_commands_tokens + get_long_prefix_parser_tokens +
                   get_short_prefix_parser_tokens + get_parsers_tokens +
                   parse_tokens + print_help_tokens +
                   print_response_file_tokens + print_json_response_file_tokens;
        }
    };
    inline constexpr cli_t cli;

    constexpr v2_dtl::args_t args(int n) { return {n}; }

    constexpr v2_dtl::args_t zero_or_one_args = args(zero_or_one);
    constexpr v2_dtl::args_t zero_or_more_args = args(zero_or_more);
    constexpr v2_dtl::args_t one_or_more_args = args(one_or_more);

    // TODO: Unnamed group?

    constexpr v2_dtl::group group(char const * name) { return {name}; }
    constexpr v2_dtl::close_group close_group() { return {}; }

    template<v2_dtl::c_string... Ts>
    constexpr v2_dtl::mutex_group
    mutually_exclusive_with(char const * arg0, Ts &&... args)
    {
        return v2_dtl::mutex_group{{arg0, args...}};
    }

    constexpr v2_dtl::command command(char const * name, char const * desc = "")
    {
        return {name, desc};
    }

    constexpr v2_dtl::opt<> opt(char const * names, char const * help_text)
    {
        return {names, help_text};
    }
    constexpr v2_dtl::opt<> opt(char const * help_text)
    {
        return program_options_2::opt("", help_text);
    }

    constexpr v2_dtl::opt<>
    repeatable_opt(char const * names, char const * help_text)
    {
        return {names, help_text, 1, true};
    }
    constexpr v2_dtl::opt<> repeatable_opt(char const * help_text)
    {
        return program_options_2::repeatable_opt("", help_text);
    }

    template<typename... Choices>
        requires v2_dtl::formattable_all_same<Choices...>
    constexpr auto
    opt(char const * names,
        char const * help_text,
        v2_dtl::args_t args,
        Choices... choices)
    {
        return v2_dtl::
            opt<sizeof...(Choices), v2_dtl::choice_type_t<Choices...>>{
                names, help_text, args.value, false, {{std::move(choices)...}}};
    }
    template<typename... Choices>
        requires v2_dtl::formattable_all_same<Choices...>
    constexpr auto
    opt(char const * help_text, v2_dtl::args_t args, Choices... choices)
    {
        return program_options_2::opt(
            "", help_text, args, false, std::move(choices)...);
    }

    template<typename... Choices>
        requires v2_dtl::formattable_all_same<Choices...>
    constexpr auto repeatable_opt(
        char const * names,
        char const * help_text,
        v2_dtl::args_t args,
        Choices... choices)
    {
        return v2_dtl::
            opt<sizeof...(Choices), v2_dtl::choice_type_t<Choices...>>{
                names, help_text, args.value, true, {{std::move(choices)...}}};
    }
    template<typename... Choices>
        requires v2_dtl::formattable_all_same<Choices...>
    constexpr auto repeatable_opt(
        char const * help_text, v2_dtl::args_t args, Choices... choices)
    {
        return program_options_2::opt(
            "", help_text, args, true, std::move(choices)...);
    }

    // TODO: path(), file(), directory() (must annotate a string or path, and
    // each validates as a valid path/file/dir.)

    constexpr v2_dtl::remainder
    remainder(char const * names, char const * help_text)
    {
        return {names, help_text};
    }
    constexpr v2_dtl::remainder remainder(char const * help_text)
    {
        return {"", help_text};
    }

    constexpr v2_dtl::flag flag(char const * names, char const * help_text)
    {
        return {names, help_text};
    }
    constexpr v2_dtl::flag flag(char const * help_text)
    {
        return {"", help_text};
    }

    constexpr v2_dtl::flag
    counted_flag(char const * names, char const * help_text)
    {
        return {names, help_text, true};
    }
    constexpr v2_dtl::flag counted_flag(char const * help_text)
    {
        return {"", help_text, true};
    }

    constexpr v2_dtl::version version(
        char const * names = "--version,-v",
        char const * help_text = "{version_description}")
    {
        return {names, help_text};
    }

    // TODO: Need a way to completely disable response files.  Possibly need
    // other knobs as well.

    constexpr v2_dtl::help help(
        char const * names = "--help,-h",
        char const * help_text = "{help_description}")
    {
        return {names, help_text};
    }

    constexpr v2_dtl::response_file response_file(
        char const * names,
        char const * help_text = "{response_file_description}")
    {
        return {names, help_text};
    }

    template<typename Args>
    struct parse_command_line
    {
        parse_command_line(
            Args args,
            std::string_view program_desc,
            std::ostream & os,
            std::optional<customizable_strings const &> strings =
                std::nullopt) :
            args_(std::move(args)),
            program_desc_(program_desc),
            os_(&os),
            strings_(strings)
        {}

        parse_command_line(
            int argc,
            char const ** argv,
            std::string_view program_desc,
            std::ostream & os,
            std::optional<customizable_strings const &> strings =
                std::nullopt) :
            args_(arg_view(argc, argv)),
            program_desc_(program_desc),
            os_(&os),
            strings_(strings)
        {}

        parse_command_line(parse_command_line const &) = delete;
        parse_command_line & operator=(parse_command_line const &) = delete;

        template<typename Struct>
        operator Struct() &&
        {
            customizable_strings const default_strings = {};

            customizable_strings const * strs = nullptr;
            if (strings_) {
                strs = &*strings_;
            } else {
                strs = &default_strings;
                v2_dtl::find_global_constant<^^Struct>(strs);
            }
            Struct retval;
            v2_dtl::commands_seen_vec commands_seen;
            retval.__parse(args_, program_desc_, *os_, *strs, commands_seen);
            return retval;
        }

        Args args_;
        std::string_view program_desc_;
        std::ostream * os_;
        std::optional<customizable_strings const &> strings_;
    };

    template<range_of_string_view<char> R>
    parse_command_line(
        R &&,
        std::string_view,
        std::ostream &,
        std::optional<customizable_strings const &>)
        -> parse_command_line<std::ranges::views::all_t<R>>;

    template<typename Char>
    parse_command_line(
        int,
        Char const **,
        std::string_view,
        std::ostream &,
        std::optional<customizable_strings const &>)
        -> parse_command_line<arg_view<Char>>;

#if 0 // TODO
    namespace detail {
        // clang-format off
        consteval bool is_formattable_type(std::meta::info i) {
          return extract<bool>(substitute(^^std::formattable, {i}));
        }

        consteval void throw_unformattable(std::meta::info ty, std::meta::info member) {
          std::string str = "debug_format: ";
          str += display_string_of(ty);
          str += "::";
          str += identifier_of(member);
          str += " is not formattable.";
          throw std::invalid_argument(str);
        }

        struct debug_format {
          consteval void on_complete(std::meta::info ty) const {
            auto fmt_body = std::meta::list_builder();
            fmt_body += ^^{
              auto out = std::format_to(ctx.out(), "{}{{", ${display_string_of(ty)});
            };

            auto delim = [first=true, &fmt_body]() mutable {
              if (not first) {
                fmt_body += ^^{
                  *out++ = ',';
                  *out++ = ' ';
                };
              }
              first = false;
            };

            auto unchecked = std::meta::access_context::unchecked();
            for (auto nsdm : nonstatic_data_members_of(ty, unchecked)) {
              if (!is_formattable_type(nsdm))
                throw_unformattable(ty, nsdm);
              delim();
              fmt_body += ^^{
                out = std::format_to(out,
                  ${std::meta::str_lit(".", identifier_of(nsdm), "={}")},
                  object.$nsdm
                );
              };
            }

            fmt_body += ^^{
              *out++ = '}';
              return out;
            };

            queue_injection(^^std, ^^{
              template <>
              struct formatter<$ty> {
                constexpr auto parse(auto& ctx) { return ctx.begin(); }

                auto format($ty const& object, auto& ctx) const {
                  $fmt_body;
                }
              };
            });
          }
        };
        // clang-format om
    }

    inline constexpr detail::debug_format debug_format{};
#endif
}

#endif
