// Copyright (C) 2026 T. Zachary Laine
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
#ifndef BOOST_PROGRAM_OPTIONS_2_PARSE_COMMAND_LINE_HPP
#define BOOST_PROGRAM_OPTIONS_2_PARSE_COMMAND_LINE_HPP

#include <boost/program_options_2/fwd.hpp>
#include <boost/program_options_2/arg_view.hpp>

#include <boost/parser/parser.hpp>
#include <boost/parser/detail/text/transcode_view.hpp>

#include <boost/text/bidirectional.hpp>
#include <boost/text/case_mapping.hpp>
#include <boost/text/estimated_width.hpp>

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
#define BOOST_PROGRAM_OPTIONS_2_EXIT(code) throw code
#else
#define BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg)                           \
    std::consteval_error_str("cli-error", msg)
#define BOOST_PROGRAM_OPTIONS_2_EXIT(code) std::exit(code)
#endif

#define BOOST_PROGRAM_OPTIONS_2_INSTRUMENT_ANNOTATIONS 0
#if BOOST_PROGRAM_OPTIONS_2_INSTRUMENT_ANNOTATIONS
#define BOOST_PROGRAM_OPTIONS_2_ANNOTATION(str) std::constexpr_print_str(str)
#else
#define BOOST_PROGRAM_OPTIONS_2_ANNOTATION(str)
#endif


namespace boost::program_options_2 {
    using commands_seen_vec = boost::container::small_vector<std::string, 16>;

    using help_string_function_type =
        std::string (*)(configuration const &, commands_seen_vec const &);

    template<typename T>
    constexpr auto custom_argument_parser_for = parser::eps;

    namespace v2_dtl {
        inline constexpr int min_col_gap = 2;
        inline constexpr int max_col_width = 80;
        inline constexpr int max_option_col_width = 24;
        inline constexpr int zero_or_one = -1;
        inline constexpr int zero_or_more = -2;
        inline constexpr int one_or_more = -3;
        inline const auto fs_sep = std::filesystem::path::preferred_separator;
    }

    /** Holds all the user-facing configury, especially text, used in the
        library.  Replace any or all of these values with your own, to do
        localization, internationalization, or just to customize the output to
        your liking.

        When replacing a string that contains one or more placeholders
        (`"{}"`), the results are erroneous if the replacement string has a
        different number of placeholders.

        The epilog string is empty by default.  If you replace it with a
        nonempty string, it will be printed at the end of the help summary
        text, after a blank line. */
    struct configuration
    {
        std::string_view usage_text = "usage: ";
        std::string_view command_placeholder_text = "COMMAND";
        std::string_view positional_section_text = "positional arguments:";
        std::string_view optional_section_text = "optional arguments:";
        std::string_view commands_section_text = "commands:";
        std::string_view group_section_text = "{}:";
        std::string_view help_names = "-h,--help";
        std::string_view help_description = "Print this help message and exit";
        std::string_view version_description = "Print the version and exit";
        std::string_view response_file_description =
            "Load the given response file, and parse the options it contains; "
            "'@file' works as well";
        std::string_view command_help_note =
            "Use '{} CMD {}' for help on command CMD.";
        std::string_view response_file_note =
            "response files:\n  Use '@file' to load a file containing "
            "command line arguments.";
        std::string_view epilog = "";

        std::string_view default_value_note = " (default: {})";

        std::string_view mutually_exclusive_begin =
            " (may not be used with '{}'";
        std::string_view mutually_exclusive_continue = ", '{}'";
        std::string_view mutually_exclusive_continue_final = " or '{}'";
        std::string_view mutually_exclusive_end = ")";

        std::string_view short_option_prefix = "-";
        std::string_view long_option_prefix = "--";
        std::string_view response_file_prefix = "@";

        std::array<std::string_view, 12> parse_errors = {
            {"error: unrecognized argument '{}'",
             "error: wrong number of arguments for '{}'",
             "error: cannot parse argument '{}'",
             "error: '{}' is not one of the allowed choices for '{}'",
             "error: unexpected positional argument '{}'",
             "error: one or more missing positional arguments, starting with "
             "'{}'",
             "error: '{}' may not be used with '{}'",
             "error: expected a command",
             "error: non-repeatable option '{}' was repeated",
             "error: command '{}' must not come before argument '{}'",
             "error: short option '{}' must come last when combined with other "
             "short options ('{}')",
             "error: '{}' contains unknown combined short options '{}'"}};

        // validation errors
        std::string_view path_not_found = "error: path '{}' not found";
        std::string_view file_not_found = "error: file '{}' not found";
        std::string_view directory_not_found =
            "error: directory '{}' not found";
        std::string_view found_file_not_directory =
            "error: '{}' is a file, but a directory was expected";
        std::string_view found_directory_not_file =
            "error: '{}' is a directory, but a file was expected";
        std::string_view cannot_read = "error: cannot open '{}' for reading";

        int min_column_gap = v2_dtl::min_col_gap;
        int max_column_width = v2_dtl::max_col_width;
        int max_option_column_width = v2_dtl::max_option_col_width;

        std::function<std::string(std::string_view)> to_placeholder;
    };

    namespace v2_dtl {
        template<typename T, size_t N = 16>
        using small_vec = boost::container::small_vector<T, N>;

        template<typename SmallVec, std::ranges::range R>
        void assign_range(SmallVec & v, R && r)
        {
            for (auto && e : r) {
                v.emplace_back(std::forward_like<R>(e));
            }
        }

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

        template<typename T>
        constexpr auto is_valid_custom_arg_parser()
        {
            constexpr auto p = custom_argument_parser_for<T>;
            using p_type = std::remove_cvref_t<decltype(p)>;
            if constexpr (std::same_as<
                              p_type,
                              std::remove_cvref_t<decltype(parser::eps)>>) {
                return std::false_type{};
            } else if constexpr (!parser::detail::
                                     derived_from_parser_interface_v<p_type>) {
                char const * msg = v2_dtl::to_static_string(
                    "boost::program_options_2::custom_argument_parser_for<",
                    display_string_of(^^T),
                    "> must be a boost::parser::iterator_interface value, but "
                    "it is instead a value of type '",
                    display_string_of(^^p_type),
                    "'.");
                std::constexpr_warning_str("bad_parser", msg);
                return std::false_type{};
            } else {
                using attr_type =
                    parser::attribute_t<std::u8string_view, p_type>;
                constexpr auto retval =
                    std::integral_constant<bool, std::same_as<attr_type, T>>{};
                if constexpr (!retval) {
                    char const * msg = v2_dtl::to_static_string(
                        "boost::program_options_2::custom_argument_parser_for<"
                        "T> must be a Boost.Parser parser whose attribute type "
                        "is 'T', but the attribute type of "
                        "boost::program_options_2::custom_argument_parser_for<",
                        display_string_of(^^T),
                        "> is instead '",
                        display_string_of(^^attr_type),
                        "'.");
                    std::constexpr_warning_str("bad_parser", msg);
                }
                return retval;
            }
        }

        inline std::string print_parse_error(
            configuration const & config,
            detail::parse_option_error error,
            std::string_view cl_arg_or_opt_name,
            std::string_view opt_name = {})
        {
            auto const error_str = config.parse_errors[(int)error - 1];
            std::string retval = std::format(
                std::dynamic_format(error_str), cl_arg_or_opt_name, opt_name);
            retval += '\n';
            return retval;
        }

        inline configuration const default_strs;

        consteval std::meta::info namespace_of(std::meta::info t)
        {
            while (std::meta::has_parent(t)) {
                auto const p = parent_of(t);
                if (is_namespace(p))
                    return p;
                if (p == t)
                    break;
                t = p;
            }
            return ^^::;
        }

        template<typename T, std::meta::info Namespace>
        consteval auto constants_of_type()
        {
            std::vector<std::meta::info> retval;
            for (std::meta::info m : members_of(
                     Namespace, std::meta::access_context::unchecked())) {
                if (is_variable(m) && is_const_type(type_of(m)) &&
                    std::meta::remove_const(type_of(m)) == ^^T) {
                    retval.push_back(m);
                }
            }
            return retval;
        }

        template<std::meta::info Struct>
        void find_associated_config(configuration const *& result)
        {
            constexpr auto configs = v2_dtl::
                constants_of_type<configuration, namespace_of(Struct)>();
            if constexpr (configs.size() == 1u) {
                result = &[:configs[0]:];
            } else if constexpr (1u < configs.size()) {
                std::constexpr_warning_str(
                    "warning",
                    "There are at least two global constants of type "
                    "program_options_2::configuration in the same namespace as "
                    "the settings struct type.  They will not be used; "
                    "program_options_2::configuration{} will be used instead.");
            }
        }

        inline validation_result validate_response_file(
            std::string_view file, configuration const & config)
        {
            namespace fs = std::filesystem;
            fs::path p(file.begin(), file.end());
            std::error_code ec;
            auto const status = fs::status(p, ec);
            if (ec || !fs::exists(status) ||
                status.type() == fs::file_type::unknown) {
                return {
                    false,
                    std::format(
                        std::dynamic_format(config.file_not_found), file)};
            }
            if (fs::is_directory(status)) {
                return {
                    false,
                    std::format(
                        std::dynamic_format(config.found_directory_not_file),
                        file)};
            }
            if (!std::ifstream(p.string())) {
                return {
                    false,
                    std::format(std::dynamic_format(config.cannot_read), file)};
            }
            return {};
        }

        struct args_t
        {
            int value = 1;
        };

        template<int NumChoices = 0, typename ChoiceType = no_value>
        struct opt
        {
            using choice_type = std::remove_cvref_t<ChoiceType>;

            consteval auto
            with_arg_display_string(char const * arg_display_string)
            {
                if (!args) {
                    char const * msg = v2_dtl::to_static_string(
                        "Cannot add arg display string '",
                        arg_display_string,
                        "' to opt() that takes no arguments.");
                    BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                }
                auto retval = *this;
                retval.arg_display_string = arg_display_string;
                return retval;
            }

            char const * names;
            char const * help_text;
            int args = 1;
            bool repeatable = false;
            std::array<choice_type, NumChoices> choices;
            char const * arg_display_string = nullptr;
        };

        consteval bool is_opt(std::meta::info i_)
        {
            std::meta::info i = std::meta::remove_cv(dealias(i_));
            return has_template_arguments(i) && template_of(i) == ^^opt;
        }

        struct flag
        {
            char const * names;
            char const * help_text;
            bool repeatable = false;
            char const * arg_display_string = nullptr;
        };

        struct remainder
        {
            consteval auto
            with_arg_display_string(char const * arg_display_string)
            {
                auto retval = *this;
                retval.arg_display_string = arg_display_string;
                return retval;
            }
            char const * names;
            char const * help_text;
            char const * arg_display_string = nullptr;
        };

        struct version
        {
            char const * names;
            char const * help_text;
        };

        struct help_option_for_printing
        {
            char const * names;
            char const * help_text;
        };

        struct response_file
        {
            consteval auto
            with_arg_display_string(char const * arg_display_string)
            {
                auto retval = *this;
                retval.arg_display_string = arg_display_string;
                return retval;
            }
            char const * names;
            char const * help_text;
            char const * arg_display_string = nullptr;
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
            consteval std::meta::token_sequence
            inject_members(std::meta::info this_struct) const;

            char const * names;
            char const * help_text;
        };

        struct mutex_group
        {
            // excludes the member with the annotation
            std::vector<char const *> other_members;
        };

        template<typename T>
        concept c_string = std::same_as<std::decay_t<T>, char const *>;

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
            char const * member_identifier = "";
            int group = -1;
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
            help_option_for_printing,
            std::string,
            0,
            true,
            false,
            false,
            std::array<char const *, 1>{""},
            std::array<int, 0>{}>
        phony_help_option(std::string const & names, std::string const & desc)
        {
            return {{names.c_str(), desc.c_str()}};
        }

        inline option_wrapper<
            opt<>,
            std::string,
            0,
            false,
            false,
            false,
            std::array<char const *, 1>{""},
            std::array<int, 0>{}>
        phony_command_option(std::string const & names)
        {
            return {{names.c_str(), ""}};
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

        template<typename T, typename U>
        concept can_emplace_back = requires(T x, U y) {
            { x.emplace_back(y) };
        };

        template<typename T>
        concept sequence_container =
            std::ranges::range<T> &&
            can_emplace_back<T, std::ranges::range_value_t<T>>;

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

        template<typename Names>
        bool
        names_are_positional(Names const & names, configuration const & config)
        {
            for (auto name_ : names) {
                std::string_view name(name_);
                if (name.starts_with(config.short_option_prefix) ||
                    name.starts_with(config.long_option_prefix)) {
                    return false;
                }
            }
            return true;
        }

        template<wrapped_option Option>
        bool is_positional(Option const & opt, configuration const & config)
        {
            using option_type = typename Option::option_type;
            if constexpr (dealias(^^option_type) == ^^remainder)
                return true;
            else if constexpr (Option::optional)
                return false;
            else if constexpr (!v2_dtl::is_opt(^^option_type))
                return false;
            else
                return v2_dtl::names_are_positional(opt.names_array, config);
        }

        template<unwrapped_option Option>
        std::string print_choices(Option const & opt)
        {
            std::string retval;
            if constexpr (v2_dtl::has_choices<Option>()) {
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
        char const * arg_display_string(Option const & opt)
        {
            if constexpr (requires { opt.arg_display_string; })
                return opt.arg_display_string;
            else
                return nullptr;
        }

        template<unwrapped_option Option>
        constexpr int args(Option const & opt)
        {
            if constexpr (
                std::same_as<Option, flag> || std::same_as<Option, version> ||
                std::same_as<Option, help_option_for_printing>) {
                return 0;
            } else if constexpr (std::same_as<Option, remainder>) {
                return v2_dtl::zero_or_more;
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
            return args == v2_dtl::zero_or_more || args == v2_dtl::zero_or_one;
        }

        template<unwrapped_option Option>
        bool multi_arg(Option const & opt)
        {
            int const args = v2_dtl::args(opt);
            return args == v2_dtl::zero_or_more || args == v2_dtl::one_or_more;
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

        inline bool long_(std::string_view name, configuration const & config)
        {
            return name.starts_with(config.long_option_prefix);
        }
        inline bool short_(std::string_view name, configuration const & config)
        {
            return name.starts_with(config.short_option_prefix) &&
                   !v2_dtl::long_(name, config);
        }

        template<typename Names>
        std::string_view
        first_short_name(Names const & names, configuration const & config)
        {
            return v2_dtl::first_name_prefer(
                names, [&config](std::string_view sv) {
                    return v2_dtl::short_(sv, config);
                });
        }

        template<typename Names>
        std::string_view
        first_long_name(Names const & names, configuration const & config)
        {
            return v2_dtl::first_name_prefer(
                names, [&config](std::string_view sv) {
                    return v2_dtl::long_(sv, config);
                });
        }

        template<wrapped_option Option>
        std::string print_args(
            std::string_view name,
            Option const & opt,
            configuration const & config,
            bool print_leading_space)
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

                auto const arg_display_string =
                    v2_dtl::arg_display_string(opt.option);
                if (arg_display_string) {
                    retval = arg_display_string;
                } else {
                    retval += config.to_placeholder
                                  ? config.to_placeholder(name)
                                  : v2_dtl::print_uppercase(name);
                }
            }

            if (v2_dtl::multi_arg(opt.option)) {
                std::string_view const ellipsis = " ...";
                retval += ellipsis;
            }

            if (args_optional)
                retval += ']';

            return retval;
        }

        inline void append_long_prefix(
            std::string & str,
            std::string_view name,
            configuration const & config)
        {
            if (!std::ranges::starts_with(name, config.long_option_prefix) &&
                !std::ranges::starts_with(name, config.short_option_prefix)) {
                str += config.long_option_prefix;
            }
        }

        struct names_view
        {
            constexpr names_view(std::string_view names) :
                base_(std::views::split(names, std::string_view(",")))
            {}

            constexpr auto begin() const { return base_.begin(); }
            constexpr auto end() const { return base_.end(); }

        private:
            mutable decltype(std::views::split(
                std::string_view(), std::string_view())) base_;
        };

        template<typename Pred>
        std::string_view first_name_prefer(std::string_view names, Pred pred)
        {
            std::string_view prev_name;
            for (auto sv_ : names_view(names)) {
                auto const sv = std::string_view(sv_);
                if (pred(sv))
                    return sv;
                if (prev_name.empty())
                    prev_name = sv;
            }
            return prev_name;
        }

        inline std::string_view
        first_short_name(std::string_view names, configuration const & config)
        {
            return v2_dtl::first_name_prefer(
                names, [&config](std::string_view sv) {
                    return v2_dtl::short_(sv, config);
                });
        }

        inline std::string_view
        first_long_name(std::string_view names, configuration const & config)
        {
            return v2_dtl::first_name_prefer(
                names, [&config](std::string_view sv) {
                    return v2_dtl::long_(sv, config);
                });
        }

        inline std::string_view
        without_prefix(std::string_view name, configuration const & config)
        {
            if (name.starts_with(config.long_option_prefix))
                return name.substr(config.long_option_prefix.size());
            if (name.starts_with(config.short_option_prefix))
                return name.substr(config.short_option_prefix.size());
            return name;
        }

        template<typename R>
        int estimated_width(R const & r)
        {
            return text::estimated_width_of_graphemes(r | text::as_utf32);
        }

        inline void newline_and_indent(std::string & str, int first_column)
        {
            str.insert(str.begin(), '\n');
            str.insert(str.begin() + 1, first_column, ' ');
        }

        inline std::tuple<std::string, int> print_option_final(
            int first_column,
            int current_width,
            int max_width,
            std::string && str,
            bool synopsis_remainder)
        {
            // Special case: since we're printing the remainder option at the
            // end of the synopsis options, only do this linebreaking logic
            // when the remainder option text is actually added.
            auto const str_width =
                synopsis_remainder ? 0 : v2_dtl::estimated_width(str);
            if (max_width < current_width + str_width) {
                v2_dtl::newline_and_indent(str, first_column);
                current_width = first_column + str_width;
            } else {
                current_width += str_width;
            }
            return {std::move(str), current_width};
        }

        template<wrapped_option Option>
        std::tuple<std::string, int> print_option(
            configuration const & config,
            Option const & opt,
            int first_column,
            int current_width,
            int max_width,
            bool for_post_synopsis = false,
            bool use_names_array = true)
        {
            std::string str = " ";

            small_vec<std::string_view> names_copy;
            if (use_names_array) {
                v2_dtl::assign_range(names_copy, opt.names_array);
            } else {
                names_copy.resize(
                    std::ranges::count(
                        std::string_view(opt.option.names), ',') +
                    1);
                auto const view = names_view(opt.option.names);
                std::ranges::transform(view, names_copy.begin(), [](auto ptrs) {
                    return std::string_view(ptrs);
                });
            }
            std::span<std::string_view> names(names_copy);

            const bool positional = v2_dtl::is_positional(opt, config);
            if (opt.optional && !positional && !for_post_synopsis)
                str += '[';

            if (for_post_synopsis) {
                // This, plus the leading space in the first name printed
                // below, gives us a 2-space indent.
                str += ' ';
                auto const arg_display_string =
                    v2_dtl::arg_display_string(opt.option);
                if (positional && arg_display_string) {
                    std::string this_name = arg_display_string;
                    if (opt.optional)
                        v2_dtl::append_long_prefix(str, this_name, config);
                    str += this_name;
                } else {
                    bool print_separator = false;
                    for (auto name : names) {
                        if (print_separator)
                            str += ", ";
                        std::string this_name(name);
                        if (opt.optional)
                            v2_dtl::append_long_prefix(str, this_name, config);
                        str += this_name;
                        print_separator = true;
                    }
                }
            } else if (positional) {
                str += v2_dtl::print_args(names[0], opt, config, false);
            } else {
                auto const shortest_name =
                    v2_dtl::first_short_name(names, config);
                auto const trimmed_name =
                    v2_dtl::without_prefix(shortest_name, config);
                if (opt.optional)
                    v2_dtl::append_long_prefix(str, shortest_name, config);
                str += shortest_name;
                if (std::same_as<typename Option::option_type, flag> &&
                    opt.repeatable) {
                    str += '[';
                    str += trimmed_name;
                    std::string_view close = "...]";
                    str += close;
                } else {
                    str += v2_dtl::print_args(trimmed_name, opt, config, true);
                }
            }

            if (opt.optional && !positional && !for_post_synopsis)
                str += ']';

            return v2_dtl::print_option_final(
                first_column,
                current_width,
                max_width,
                std::move(str),
                !for_post_synopsis &&
                    requires(remainder const * r) { r = &opt.option; });
        }

        inline std::tuple<std::string, int> print_prog_and_commands(
            std::string_view prog, commands_seen_vec const & commands_seen)
        {
            std::tuple<std::string, int> retval;
            auto & [str, width] = retval;
            str += prog;
            width = v2_dtl::estimated_width(prog);
            for (auto const & cmd : commands_seen) {
                str += ' ';
                str += cmd;
                width += 1 + v2_dtl::estimated_width(cmd);
            }
            return retval;
        }

        template<typename Struct, typename Options, typename Commands>
        std::tuple<std::string, bool> print_help_synopsis_options(
            Options const & options,
            Commands const & commands,
            configuration const & config,
            std::span<std::string const> commands_seen,
            int first_column,
            int & current_width,
            std::string & retval)
        {
            std::string remainder_str;

            auto print_opt = [&](auto const & opt) {
                auto [str, width] = v2_dtl::print_option(
                    config,
                    opt,
                    first_column,
                    current_width,
                    config.max_column_width);
                retval += str;
                current_width = width;
            };

            template for (auto const & opt : options)
            {
                using opt_type = std::remove_cvref_t<decltype(opt)>;
                using option_type = opt_type::option_type;
                if (std::same_as<option_type, remainder>) {
                    // remainder always comes last; printed by caller
                    auto [str, width] = v2_dtl::print_option(
                        config,
                        opt,
                        first_column,
                        current_width,
                        config.max_column_width);
                    remainder_str += str;
                } else {
                    print_opt(opt);
                }
            }

            if (commands_seen.empty()) {
                return {
                    std::move(remainder_str), !!std::tuple_size_v<Commands>};
            }

            template for (auto command : commands)
            {
                if (std::ranges::contains(
                        command.names_array, commands_seen.front())) {
                    using cmd_struct_t = decltype(command)::member_type;
                    commands_seen = commands_seen.subspan(1);
                    return v2_dtl::print_help_synopsis_options<cmd_struct_t>(
                        cmd_struct_t::_v2_dtl_get_options(),
                        cmd_struct_t::_v2_dtl_get_commands(),
                        config,
                        commands_seen,
                        first_column,
                        current_width,
                        retval);
                }
            }

            std::unreachable();

            return {std::move(remainder_str), !!std::tuple_size_v<Commands>};
        }

        template<typename Struct, typename Options, typename Commands>
        std::string print_help_synopsis(
            Options const & options,
            Commands const & commands,
            configuration const & config,
            std::string_view prog,
            std::string_view prog_desc,
            commands_seen_vec const & commands_seen)
        {
            std::string retval;
            retval += config.usage_text;
            retval += ' ';

            int const usage_colon_width =
                v2_dtl::estimated_width(config.usage_text);
            auto [prog_str, prog_width] =
                v2_dtl::print_prog_and_commands(prog, commands_seen);
            retval += prog_str;

            int first_column = usage_colon_width + 1 + prog_width;
            if (config.max_column_width / 2 < first_column)
                first_column = usage_colon_width;

            int current_width = first_column;

            auto const print_opt = [&](auto const & opt,
                                       bool use_names_array = true) {
                auto [str, width] = v2_dtl::print_option(
                    config,
                    opt,
                    first_column,
                    current_width,
                    config.max_column_width,
                    false,
                    use_names_array);
                retval += str;
                current_width = width;
            };

            {
                std::string const names(config.help_names);
                std::string const desc(config.help_description);
                print_opt(v2_dtl::phony_help_option(names, desc), false);
            }

            auto [remainder_str, more_commands] =
                v2_dtl::print_help_synopsis_options<Struct>(
                    options,
                    commands,
                    config,
                    commands_seen,
                    first_column,
                    current_width,
                    retval);

            if (more_commands) {
                std::string const names(config.command_placeholder_text);
                print_opt(v2_dtl::phony_command_option(names));
            }

            if (config.max_column_width <
                current_width + v2_dtl::estimated_width(remainder_str)) {
                v2_dtl::newline_and_indent(remainder_str, first_column);
            }
            retval += remainder_str;

            if (prog_desc.empty()) {
                retval += '\n';
            } else {
                retval += "\n\n";
                retval += prog_desc;
                retval += '\n';
            }

            return retval;
        }

        template<typename Options>
        bool no_response_file_option(Options const & options)
        {
            template for (auto const & [option, name, _] : options)
            {
                (void)name;
                if constexpr (
                    remove_cvref(type_of(^^option)) == ^^response_file) {
                    return false;
                }
            }
            return true;
        }

        inline std::string print_wrapped_column(
            std::string_view str, int min_column, int max_width)
        {
            std::string retval;

            bool need_newline = false;
            for (auto range : text::bidirectional_subranges(
                     text::as_utf32(str),
                     max_width - min_column,
                     [](auto first, auto last) {
                         return v2_dtl::estimated_width(text::as_utf32(
                             std::ranges::subrange(first, last)));
                     })) {
                if (need_newline) {
                    retval += '\n';
                    retval.append(min_column, ' ');
                    need_newline = false;
                }
                retval.append_range(range | text::as_utf8);
                if (range.allowed_break())
                    need_newline = true;
            }

            return retval;
        }

        inline std::string print_options_and_descs(
            detail::printed_section_vec const & names_and_descs,
            int description_column,
            int min_column_gap,
            int max_width)
        {
            std::string retval;

            bool first = true;
            for (auto const & name_and_desc : names_and_descs) {
                if (!first)
                    retval += '\n';
                retval += name_and_desc.printed_names;
                int const limit = description_column - min_column_gap;
                int const needed_spacing =
                    name_and_desc.estimated_width <= limit
                        ? limit - name_and_desc.estimated_width + min_column_gap
                        : description_column;
                if (needed_spacing == description_column)
                    retval += '\n';
                retval.append(needed_spacing, ' ');
                retval += v2_dtl::print_wrapped_column(
                    name_and_desc.desc, description_column, max_width);
                first = false;
            }

            return retval;
        }

        template<int I, typename Options>
        std::string print_mutually_exclusive_options(
            Options const & options,
            configuration const & config,
            std::span<char const * const> except)
        {
            std::string retval;
            small_vec<std::span<char const * const>> option_names;
            template for (auto const & opt : options)
            {
                using opt_type = std::remove_cvref_t<decltype(opt)>;
                std::span<char const * const> names(opt_type::names_array);
                if (names[0] != except[0] &&
                    std::ranges::contains(opt_type::exclusive_groups, I)) {
                    option_names.push_back(names);
                }
            }

            std::string this_name;
            auto const printable_name = [&](std::string_view name) {
                this_name.clear();
                v2_dtl::append_long_prefix(this_name, name, config);
                this_name += name;
                return std::string_view(this_name);
            };

            retval += std::format(
                std::dynamic_format(config.mutually_exclusive_begin),
                printable_name(option_names[0][0]));
            option_names.erase(option_names.begin());
            std::string last_one;
            if (!option_names.empty()) {
                last_one = std::format(
                    std::dynamic_format(
                        config.mutually_exclusive_continue_final),
                    printable_name(option_names.back()[0]));
                option_names.pop_back();
            }
            for (auto option_name : option_names) {
                retval += std::format(
                    std::dynamic_format(config.mutually_exclusive_continue),
                    printable_name(option_name[0]));
            }
            retval += last_one;
            retval += config.mutually_exclusive_end;
            return retval;
        }

        template<typename Struct, typename Option>
        auto
        get_default(std::optional<Struct> & default_s, Option const & option)
        {
            using option_type = std::remove_cvref_t<Option>;
            using member_type = typename option_type::member_type;
            if constexpr (
                option_type::optional && option_type::has_default &&
                v2_dtl::is_optional(^^member_type)) {
                if (!default_s)
                    default_s = Struct();
                return (*default_s).*option.member_ptr;
            } else {
                return std::optional<int>{};
            }
        }

        using groups_printed_vec = small_vec<int>;

        template<
            typename Struct,
            typename Options,
            wrapped_option Option,
            size_t N>
        void print_post_synopsis_option(
            std::optional<Struct> & default_s,
            Options const & options,
            configuration const & config,
            Option const & option,
            bool print_commands,
            detail::all_printed_sections & printed_sections,
            int & max_option_length,
            bool & commands_printed,
            groups_printed_vec & groups_printed,
            std::array<group, N> const & groups,
            bool use_names_array = true)
        {
            auto process_single_opt = [&](auto const & curr_opt,
                                          bool printing_group) {
                detail::printed_section_vec * vec_ptr =
                    v2_dtl::is_positional(curr_opt, config)
                        ? &printed_sections[0].second
                        : &printed_sections[1].second;
                if (printing_group)
                    vec_ptr = &printed_sections.back().second;
                detail::printed_section_vec & vec = *vec_ptr;

                auto [names_str, width] = v2_dtl::print_option(
                    config, curr_opt, 0, 0, INT_MAX, true, use_names_array);
                std::string desc_str;
                if (curr_opt.option.help_text ==
                    std::string_view("{version_description}")) {
                    desc_str = config.version_description;
                } else if (
                    curr_opt.option.help_text ==
                    std::string_view("{response_file_description}")) {
                    desc_str = config.response_file_description;
                } else {
                    desc_str = curr_opt.option.help_text;
                }

                if (auto default_ = v2_dtl::get_default(default_s, curr_opt)) {
                    desc_str += std::format(
                        std::dynamic_format(config.default_value_note),
                        *default_);
                }

                template for (constexpr auto i : Option::exclusive_groups)
                {
                    using opt_type = std::remove_cvref_t<decltype(curr_opt)>;
                    desc_str += v2_dtl::print_mutually_exclusive_options<i>(
                        options,
                        config,
                        std::span<char const * const>(opt_type::names_array));
                }

                vec.emplace_back(
                    std::move(names_str), std::move(desc_str), width);
                max_option_length = (std::max)(max_option_length, width);
            };

            if (0 <= option.group) {
                groups_printed.resize(option.group + 1);
                if (groups_printed[option.group])
                    return;

                printed_sections.emplace_back(
                    std::format(
                        std::dynamic_format(config.group_section_text),
                        groups[option.group].name),
                    detail::printed_section_vec{});

                template for (auto const & opt : options)
                {
                    if (opt.group == option.group)
                        process_single_opt(opt, true);
                }

                groups_printed[option.group] = 1;
            } else {
                process_single_opt(option, false);
            }
        }

        constexpr std::string_view cmd_sec_name =
            "__COMMANDS__unlikely_name_345__!";

        template<typename Struct, typename Options, typename Commands, size_t N>
        void print_help_post_synopsis_options(
            std::optional<Struct> & default_s,
            Options const & options,
            Commands const & commands,
            configuration const & config,
            std::span<std::string const> commands_seen,
            bool & commands_printed,
            int & max_option_length,
            detail::all_printed_sections & printed_sections,
            std::array<group, N> const & groups)
        {
            groups_printed_vec groups_printed;

            template for (auto const & option : options)
            {
                v2_dtl::print_post_synopsis_option(
                    default_s,
                    options,
                    config,
                    option,
                    true,
                    printed_sections,
                    max_option_length,
                    commands_printed,
                    groups_printed,
                    groups);
            }

            if (!commands_seen.empty()) {
                template for (auto const & command : commands)
                {
                    if (std::ranges::contains(
                            command.names_array, commands_seen.front())) {
                        using cmd_struct_t =
                            std::remove_cvref_t<decltype(command)>::member_type;
                        commands_seen = commands_seen.subspan(1);
                        std::optional<cmd_struct_t> cmd_default_s;
                        v2_dtl::print_help_post_synopsis_options(
                            cmd_default_s,
                            cmd_struct_t::_v2_dtl_get_options(),
                            cmd_struct_t::_v2_dtl_get_commands(),
                            config,
                            commands_seen,
                            commands_printed,
                            max_option_length,
                            printed_sections,
                            cmd_struct_t::_v2_dtl_groups);
                        return;
                    }
                }
            }

            if (std::tuple_size_v<Commands> &&
                (printed_sections.size() < 3u ||
                 printed_sections[2].first != cmd_sec_name)) {
                printed_sections.insert(
                    printed_sections.begin() + 2,
                    {std::string(cmd_sec_name), {}});
                commands_printed = true;
            }
            template for (auto const & command : commands)
            {
                detail::printed_section_vec & vec = printed_sections[2].second;
                vec.emplace_back(
                    std::string(config.min_column_gap, ' ') +
                        command.option.names,
                    command.option.help_text,
                    0);
                auto const opt_width =
                    v2_dtl::estimated_width(vec.back().printed_names);
                vec.back().estimated_width = opt_width;
                max_option_length = (std::max)(max_option_length, opt_width);
            }
        }

        inline bool use_response_files(configuration const & config)
        {
            return !config.response_file_description.empty() &&
                   !config.response_file_description.empty() &&
                   !config.response_file_prefix.empty();
        }

        template<typename Struct, typename Options, typename Commands, size_t N>
        std::string print_help_post_synopsis(
            Options const & options,
            Commands const & commands,
            configuration const & config,
            std::string_view argv0,
            commands_seen_vec const & commands_seen,
            std::array<group, N> const & groups)
        {
            std::string retval;

            bool commands_printed = false;
            int max_option_length = 0;
            detail::all_printed_sections printed_sections(2);
            std::optional<Struct> default_s;

            {
                groups_printed_vec groups_printed;
                std::string const names(config.help_names);
                std::string const desc(config.help_description);
                v2_dtl::print_post_synopsis_option(
                    default_s,
                    options,
                    config,
                    v2_dtl::phony_help_option(names, desc),
                    true,
                    printed_sections,
                    max_option_length,
                    commands_printed,
                    groups_printed,
                    groups,
                    false);
            }

            v2_dtl::print_help_post_synopsis_options(
                default_s,
                options,
                commands,
                config,
                commands_seen,
                commands_printed,
                max_option_length,
                printed_sections,
                groups);

            // max_option_length includes a 2-space initial sequence, which
            // acts as an indent.
            int const description_column = (std::min)(
                max_option_length + config.min_column_gap,
                config.max_option_column_width);

            bool need_line_break = false;
            auto const line_break = [&] {
                if (need_line_break) {
                    retval += "\n";
                    need_line_break = false;
                }
            };

            if (commands_printed) {
                detail::printed_section_vec & printed_commands =
                    printed_sections[2].second;
                line_break();
                retval += "\n";
                retval += config.commands_section_text;
                retval += '\n';
                retval += v2_dtl::print_options_and_descs(
                    printed_commands,
                    description_column,
                    config.min_column_gap,
                    config.max_column_width);
                need_line_break = true;
            }

            detail::printed_section_vec & printed_positionals =
                printed_sections[0].second;
            if (!printed_positionals.empty()) {
                line_break();
                retval += "\n";
                retval += config.positional_section_text;
                retval += '\n';
                retval += v2_dtl::print_options_and_descs(
                    printed_positionals,
                    description_column,
                    config.min_column_gap,
                    config.max_column_width);
                need_line_break = true;
            }

            detail::printed_section_vec & printed_arguments =
                printed_sections[1].second;
            if (!printed_arguments.empty()) {
                line_break();
                retval += "\n";
                retval += config.optional_section_text;
                retval += '\n';
                retval += v2_dtl::print_options_and_descs(
                    printed_arguments,
                    description_column,
                    config.min_column_gap,
                    config.max_column_width);
                need_line_break = true;
            }

            // grouped options
            for (auto const & [name_and_desc, printed_opts] :
                 std::ranges::drop_view{printed_sections, 2}) {
                if (name_and_desc == cmd_sec_name)
                    continue;
                line_break();
                retval += "\n";
                retval += name_and_desc;
                retval += '\n';
                retval += v2_dtl::print_options_and_descs(
                    printed_opts,
                    description_column,
                    config.min_column_gap,
                    config.max_column_width);
                need_line_break = true;
            }

            if (v2_dtl::use_response_files(config) &&
                v2_dtl::no_response_file_option(options)) {
                line_break();
                retval += "\n";
                retval += config.response_file_note;
                retval += '\n';
                need_line_break = true;
            }

            if (!config.epilog.empty()) {
                line_break();
                retval += "\n";
                retval += config.epilog;
                retval += '\n';
                need_line_break = true;
            }

            if (commands_printed) {
                line_break();
                auto const help = names_view(config.help_names);
                retval += std::format(
                    std::dynamic_format(config.command_help_note),
                    argv0,
                    std::string_view(*help.begin()));
                retval += '\n';
                need_line_break = true;
            }

            while (retval.ends_with("\n\n")) {
                retval.pop_back();
            }

            if (retval.empty() || retval.back() != '\n')
                retval += '\n';

            return retval;
        }

        template<char Sep>
        constexpr std::string trim_separators(std::string && retval)
        {
            auto const not_sep = [](auto c) { return c != Sep; };
            auto const first = std::ranges::find_if(retval, not_sep);
            auto const last_range = std::ranges::find_last_if(retval, not_sep);
            auto const last =
                last_range.empty() ? last_range.end() : last_range.begin() + 1;
            auto const new_size = last - first;
            std::copy_backward(first, last, retval.begin() + new_size);
            retval.resize(new_size);
            return retval;
        }

        template<char Sep>
        constexpr std::string
        separate_identifier_subparts_with(std::string_view str)
        {
            static_assert(Sep == '_' || Sep == '-');

            constexpr char other_sep = Sep == '-' ? '_' : '-';

            if (text::is_lower(str | text::as_utf32) &&
                !std::ranges::contains(str, other_sep)) {
                return v2_dtl::trim_separators<Sep>(std::string{str});
            }

            std::string retval;

            // Word-break based on underscores, dashes, and lower -> upper
            // transitions, to detect subparts of snake_case, kabob-case, and
            // camelCase/PascalCase.
            auto const identifier_break = [](char32_t,
                                             char32_t prev,
                                             char32_t curr,
                                             char32_t next,
                                             char32_t) {
                if ((prev == '_') != (curr == '_'))
                    return true;
                if ((prev == '-') != (curr == '-'))
                    return true;
                if (text::is_lower(&prev, &prev + 1) &&
                    text::is_upper(&curr, &curr + 1)) {
                    return true;
                }
                if (text::is_upper(&prev, &prev + 1) &&
                    text::is_upper(&curr, &curr + 1) &&
                    text::is_lower(&next, &next + 1)) {
                    return true;
                }
                return false;
            };

            bool need_sep = false;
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
                    need_sep = false;
                } else {
                    if (need_sep)
                        retval += Sep;
                    retval.append_range(range | text::as_utf8);
                    need_sep = true;
                }
            }

            return v2_dtl::trim_separators<Sep>(std::move(retval));
        }

        constexpr std::string to_snake_case(std::string_view str)
        {
            std::string retval;
            std::string separated =
                v2_dtl::separate_identifier_subparts_with<'_'>(str);
            text::to_lower(
                separated | text::as_utf32,
                text::from_utf32_back_inserter(retval));
            return retval;
        }

        constexpr std::string to_scream_snake_case(std::string_view str)
        {
            std::string retval;
            std::string separated =
                v2_dtl::separate_identifier_subparts_with<'_'>(str);
            text::to_upper(
                separated | text::as_utf32,
                text::from_utf32_back_inserter(retval));
            return retval;
        }

        constexpr std::string to_kabob_case(std::string_view str)
        {
            std::string retval;
            std::string separated =
                v2_dtl::separate_identifier_subparts_with<'-'>(str);
            text::to_lower(
                separated | text::as_utf32,
                text::from_utf32_back_inserter(retval));
            return retval;
        }

        struct name_parse_result
        {
            int option_parser = -1;
            int chars_consumed = -1;
            bool is_short = false;
        };

        template<typename Struct>
        struct parser_globals
        {
            Struct * s = nullptr;
            configuration const * config = nullptr;

            name_parse_result parse_result;
        };

        // About this name parser: it looks weird, because it is.  To parse
        // names of short- and long-prefixed optional/nonpositional options,
        // we need to know the short and long option prefixes from
        // config. Those are not always available as
        // compile-time constants.  Let's say here that they are "-" and "--",
        // repectively.  Notionally, we want parsers that can parse lit("-")
        // >> ("a" | "b" | "c" | ...), where "a", "b", etc., are all the
        // possible short options names, and lit("--") >> ("aaa" | "bbb" |
        // "ccc" | ...), where "aaa", "bbb", etc., are all the possible long
        // options names.  To pull this off, we need to get the short and long
        // prefixes as runtime values, and then parse using those config.
        // Since we cannot write that at compile time, we return an epsilon
        // parser that takes the entire input (a single token from the CL),
        // and parses that, at runtime.  That's what's happening in the
        // `parse` semantic actions below.

        enum struct prefix { unknown, short_, long_ };

        template<prefix Prefix, int I, char const * Name>
        constexpr auto single_name_parser()
        {
            auto const parse = [](auto & ctx) {
                auto const & config = *_globals(ctx).config;
                std::string_view name = Name;
                bool const has_long_prefix =
                    name.starts_with(config.long_option_prefix);
                bool const has_short_prefix =
                    name.starts_with(config.short_option_prefix);
                bool const is_short = has_short_prefix && !has_long_prefix;
                if (is_short != (Prefix == prefix::short_)) {
                    _pass(ctx) = false;
                    return;
                }

                auto rest = name;
                if (has_short_prefix || has_long_prefix) {
                    auto const option_prefix = is_short
                                                   ? config.short_option_prefix
                                                   : config.long_option_prefix;
                    rest = name.substr(option_prefix.size());
                }
                auto const action =
                    [&, size = rest.size(), is_short](auto & ctx) {
                        _globals(ctx).parse_result.option_parser = I;
                        _globals(ctx).parse_result.chars_consumed = size;
                        _globals(ctx).parse_result.is_short = is_short;
                    };
                auto const name_p = parser::with_globals(
                    parser::lit(rest)[action], _globals(ctx));

                auto f = _begin(ctx);
                auto const l = _end(ctx);
                if (!parser::prefix_parse(f, l, name_p))
                    _pass(ctx) = false;
                else if (!is_short && f != l)
                    _pass(ctx) = false;
            };

            return parser::eps[parse];
        }

        inline std::u8string_view to_utf8_sv(std::string_view sv)
        {
            return std::u8string_view(
                reinterpret_cast<char8_t const *>(sv.data()), sv.size());
        }

        template<typename Struct, typename ShortParser, typename LongParser>
        std::optional<name_parse_result> known_optional_option(
            Struct const & s,
            std::string_view char_token,
            ShortParser const & short_p,
            LongParser const & long_p,
            configuration const & config,
            prefix prefix_ = prefix::unknown)
        {
            // prefix_ is the prefix already parsed by the caller, if any.
            BOOST_ASSERT(
                prefix_ == prefix::short_ || prefix_ == prefix::unknown);

            auto token = to_utf8_sv(char_token);

            if (prefix_ == prefix::short_) {
                if (parser::parse(token, short_p))
                    return s._v2_dtl_parser_globals.parse_result;
                return std::nullopt;
            }

            if (char_token.starts_with(config.long_option_prefix)) {
                int const prefix_size = config.long_option_prefix.size();
                token = token.substr(prefix_size);
                auto f = token.begin();
                auto const l = token.end();
                if (parser::prefix_parse(f, l, long_p)) {
                    auto retval = s._v2_dtl_parser_globals.parse_result;
                    retval.chars_consumed += prefix_size;
                    return retval;
                }
                return std::nullopt;
            }

            if (char_token.starts_with(config.short_option_prefix)) {
                int const prefix_size = config.short_option_prefix.size();
                token = token.substr(prefix_size);
                auto f = token.begin();
                auto const l = token.end();
                if (parser::prefix_parse(f, l, short_p)) {
                    auto retval = s._v2_dtl_parser_globals.parse_result;
                    retval.chars_consumed += prefix_size;
                    return retval;
                }
                return std::nullopt;
            }

            return std::nullopt;
        }

        inline std::pair<int, int> min_max_for_args(int args)
        {
            auto min_reps = args;
            auto max_reps = args;
            if (min_reps < 0)
                min_reps = min_reps == v2_dtl::one_or_more ? 1 : 0;
            if (max_reps < 0)
                max_reps = max_reps == v2_dtl::zero_or_one ? 1 : INT_MAX;
            return {min_reps, max_reps};
        }

        template<
            typename Struct,
            typename OptParser,
            typename ShortParser,
            typename LongParser,
            typename ArgsIter,
            typename FailFn>
        void parse_args_into(
            Struct & s,
            OptParser const & parser,
            ShortParser const & short_p,
            LongParser const & long_p,
            configuration const & config,
            ArgsIter & first,
            ArgsIter last,
            int args,
            std::string_view fail_name,
            FailFn && fail)
        {
            auto [min_reps, max_reps] = v2_dtl::min_max_for_args(args);
            int reps = 0;
            for (; reps < max_reps && first != last; ++reps, ++first) {
                std::string_view token = *first;
                if (v2_dtl::known_optional_option(
                        s, token, short_p, long_p, config)) {
                    break;
                }

                if (!parser::parse(to_utf8_sv(*first), parser)) {
                    if (reps < min_reps) {
                        fail(
                            detail::parse_option_error::cannot_parse_arg,
                            fail_name);
                    } else {
                        break;
                    }
                }
            }

            if (reps < min_reps) {
                fail(
                    detail::parse_option_error::wrong_number_of_args,
                    fail_name);
            }
        }

        template<typename Struct, typename Commands, typename ArgsIter>
        void process_commands_for_help(
            Struct const & s,
            Commands const & commands,
            ArgsIter & first,
            ArgsIter last,
            commands_seen_vec & commands_seen)
        {
            while (first != last) {
                std::string_view token = *first;
                ++first;

                template for (auto const & command : commands)
                {
                    if (std::ranges::any_of(command.names_array, token)) {
                        auto const * command_struct =
                            (s.*command.member_ptr)
                                .template emplace<
                                    decltype(command)::member_type>();
                        using cmd_struct_t =
                            std::remove_cvref_t<decltype(*command_struct)>;
                        commands_seen.emplace_back(token);
                        v2_dtl::process_commands_for_help(
                            *command_struct,
                            cmd_struct_t::_v2_dtl_get_commands(),
                            first,
                            last,
                            commands_seen);
                        break;
                    }
                }
            }
        }

        template<typename F>
        struct scope_guard
        {
            explicit scope_guard(F && f) : f_((F &&)f) {}
            scope_guard(scope_guard const &) = delete;
            scope_guard & operator=(scope_guard const &) = delete;
            ~scope_guard()
            {
                if (!released_)
                    f_();
            }
            void release() { released_ = true; }

        private:
            F f_;
            bool released_ = false;
        };

        template<
            int NumExclGroups,
            typename Struct,
            typename Options,
            typename Commands,
            typename OptParsers,
            typename ShortParser,
            typename LongParser,
            typename ArgsIter,
            typename PrintHelpFn>
        detail::parse_option_result parse_options_into(
            Struct & s,
            Options const & options,
            Commands const & commands,
            OptParsers const & opt_parsers,
            ShortParser const & short_p,
            LongParser const & long_p,
            parser_globals<Struct> & globals,
            configuration const & config,
            bool deserializing,
            std::string_view argv0,
            std::string_view program_desc,
            ArgsIter & first,
            ArgsIter last,
            bool skip_first,
            commands_seen_vec & commands_seen,
            std::ostream & out,
            std::ostream & err,
            PrintHelpFn && print_help)
        {
            constexpr int unseen_positional = -1;
            constexpr int seen_positional = -2;

            if (skip_first)
                ++first;

            auto const fail = [&](detail::parse_option_error error,
                                  std::string_view cl_arg_or_opt_name = {},
                                  std::string_view opt_name = {}) {
                err << v2_dtl::print_parse_error(
                           config, error, cl_arg_or_opt_name, opt_name)
                    << '\n';
                print_help(err);
                BOOST_PROGRAM_OPTIONS_2_EXIT(1);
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
            std::span<char const * const> version_names;
            std::string_view version_str;
            response_file const * response_file_opt = nullptr;
            std::span<char const * const> response_file_names;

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
                } else if constexpr (requires { version_opt = &o.option; }) {
                    version_opt = &o.option;
                    version_names =
                        std::span<char const * const>(o.names_array);
                    version_str = s.*o.member_ptr;
                } else if constexpr (requires {
                                         response_file_opt = &o.option;
                                     }) {
                    response_file_opt = &o.option;
                    response_file_names =
                        std::span<char const * const>(o.names_array);
                }
            }

            auto const found_in_command_line = [](auto f, auto l, auto names) {
                auto const it = std::find_if(f, l, [&](auto token) {
                    return std::ranges::find_if(names, [&](auto name) {
                               return std::string_view(name) == token;
                           }) != names.end();
                });
                if (it == l)
                    return std::optional<ArgsIter>{};
                return std::optional<ArgsIter>{it};
            };

            // early-out when help flag is found
            {
                auto const names = names_view(config.help_names);
                if (auto opt_last = found_in_command_line(first, last, names)) {
                    v2_dtl::process_commands_for_help(
                        s, commands, first, *opt_last, commands_seen);
                    print_help(out);
                    BOOST_PROGRAM_OPTIONS_2_EXIT(0);
                }
            }
            // early-out when version flag is found
            if (version_opt) {
                if (found_in_command_line(first, last, version_names)) {
                    out << version_str << "\n";
                    BOOST_PROGRAM_OPTIONS_2_EXIT(0);
                }
            }

            auto process_response_file = [&](std::string_view filename) {
                std::string arg(
                    filename.substr(config.response_file_prefix.size()));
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
                    long_p,
                    globals,
                    config,
                    true,
                    argv0,
                    program_desc,
                    file_first,
                    file_last,
                    false,
                    commands_seen,
                    out,
                    err,
                    print_help);
            };

            auto const validate_and_use_response_file =
                [&](std::string_view filename) {
                    validation_result const validation =
                        v2_dtl::validate_response_file(filename, config);
                    if (!validation.valid) {
                        err << text::as_utf8(validation.error) << '\n';
                        print_help(err);
                        BOOST_PROGRAM_OPTIONS_2_EXIT(1);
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

            auto const mark_as_seen = [&](auto const & opt,
                                          int i,
                                          std::string_view token) {
                if (!opt.repeatable) {
                    if (0 < options_seen[i]) {
                        fail(
                            detail::parse_option_error::repeated_option, token);
                    }
                }
                ++options_seen[i];

                template for (constexpr int group : opt.exclusive_groups)
                {
                    if (exclusives_seen[group].empty()) {
                        exclusives_seen[group] = token;
                    } else {
                        fail(
                            detail::parse_option_error::
                                too_many_mutually_exclusives,
                            token,
                            exclusives_seen[group]);
                    }
                }
            };

            bool command_processed = false;
            while (first != last) {
                std::string_view const token = *first;
                auto const next = std::ranges::next(first);
                scope_guard incr_first([&] { first = next; });

                // token names a response file
                if (v2_dtl::use_response_files(config) &&
                    token.starts_with(config.response_file_prefix)) {
                    auto const filename =
                        token.substr(config.response_file_prefix.size());
                    validate_and_use_response_file(filename);
                    continue;
                } else if (
                    next != last && response_file_opt &&
                    found_in_command_line(
                        next, std::ranges::next(next), response_file_names)) {
                    incr_first.release();
                    first = next;
                    auto const filename = *first;
                    ++first;
                    validate_and_use_response_file(filename);
                    continue;
                }

                // token is a command
                template for (auto const & command : commands)
                {
                    if (std::ranges::any_of(command.names_array, token)) {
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
                        auto cmd_short_p =
                            cmd_struct_t::_v2_dtl_get_short_prefix_parser();
                        auto cmd_long_p =
                            cmd_struct_t::_v2_dtl_get_long_prefix_parser();

                        incr_first.release();
                        first = next;
                        auto const result = v2_dtl::parse_options_into<
                            cmd_struct_t::_v2_dtl_exclusive_groups>(
                            *command_struct,
                            cmd_struct_t::_v2_dtl_get_options(),
                            cmd_struct_t::_v2_dtl_get_commands(),
                            command_struct->_v2_dtl_get_parsers(),
                            cmd_short_p,
                            cmd_long_p,
                            globals,
                            config,
                            deserializing,
                            argv0,
                            program_desc,
                            first,
                            last,
                            false,
                            commands_seen,
                            out,
                            err,
                            print_help);
                        if (result.error != detail::parse_option_error::none)
                            return result;
                        commands_seen.emplace_back(token);
                        command_processed = true;
                        break;
                    }
                }
                if (command_processed)
                    continue;

                // TODO: Provide a way to generate bash-completion scripts?

                // TODO: Add built-in handling of "--" on the command line,
                // when positional args are in play?  If not, provide an
                // example that demonstrates how simple it is to configure to
                // take "--" followed by an arbitrary number of args.

                // TODO: The long and short name parsers could be implemented
                // in terms of a static trie, like the names {"fa", "fo"}
                // could be parsed as lit('f') >> (lit('a')[fa_action] |
                // lit('o')[fo_action]).  Note that this would enable
                // automated unique abbreviation matching (see next TODO).

                // TODO: Allow automated unique abbreviation matching?

                // TODO: Do we need to add an option to the configury to allow
                // leaving off the short option prefix (a la POSIX 'tar')?

                // token is a typical option.  We loop here because small
                // options are allowed to be combined, a la POSIX 'tar'.
                // E.g., for options '-a' '-b' and '-c', one could write -abc,
                // -bca, -b -ca, etc.  Only the last such combined option is
                // allowed to take args.
                auto optional_option = v2_dtl::known_optional_option(
                    s, token, short_p, long_p, config);
                if (optional_option) {
                    auto tok = token;
                    do {
                        std::string option_token_scratch;
                        auto const this_option_tok =
                            tok.substr(0, optional_option->chars_consumed);
                        tok = tok.substr(optional_option->chars_consumed);
                        template for (constexpr auto i : options_indices)
                        {
                            if (i != optional_option->option_parser)
                                continue;

                            auto const & o = std::get<i>(options);

                            std::string_view fail_name = token;
                            if (optional_option->is_short && !tok.empty()) {
                                option_token_scratch =
                                    config.short_option_prefix;
                                option_token_scratch += this_option_tok;
                                fail_name = option_token_scratch;
                            }
                            mark_as_seen(o, i, fail_name);

                            if (int const args = v2_dtl::args(o.option)) {
                                if (!tok.empty()) {
                                    fail(
                                        detail::parse_option_error::
                                            combined_short_option_taking_args_not_last,
                                        fail_name,
                                        token);
                                }
                                incr_first.release();
                                first = next;
                                v2_dtl::parse_args_into(
                                    s,
                                    std::get<i>(opt_parsers),
                                    short_p,
                                    long_p,
                                    config,
                                    first,
                                    last,
                                    args,
                                    fail_name,
                                    fail);
                            } else {
                                auto & member = s.*o.member_ptr;
                                BOOST_ASSERT(
                                    requires(flag * f) { f = o.option; });
                                if constexpr (requires { ++member; }) {
                                    ++member;
                                } else if constexpr (requires {
                                                         member = !member;
                                                     }) {
                                    member = !member;
                                } else {
                                    std::unreachable();
                                }
                            }
                        }
                        if (!tok.empty() && optional_option->is_short) {
                            optional_option = v2_dtl::known_optional_option(
                                s,
                                tok,
                                short_p,
                                long_p,
                                config,
                                prefix::short_);
                        }
                    } while (!tok.empty() && optional_option &&
                             optional_option->is_short);

                    if (!tok.empty()) {
                        fail(
                            detail::parse_option_error::
                                unknown_combined_short_options,
                            token,
                            tok);
                    }

                    continue;
                }

                if (token.starts_with(config.short_option_prefix) ||
                    token.starts_with(config.long_option_prefix)) {
                    fail(detail::parse_option_error::unknown_arg, token);
                }

                // token is a positional
                if (positionals_seen == num_positionals) {
                    fail(detail::parse_option_error::extra_positional, token);
                }

                bool valid_positional = false;
                template for (constexpr auto i : options_indices)
                {
                    if (options_seen[i] == unseen_positional) {
                        auto const & opt = std::get<i>(options);
                        int const args = v2_dtl::args(opt.option);
                        incr_first.release();
                        v2_dtl::parse_args_into(
                            s,
                            std::get<i>(opt_parsers),
                            short_p,
                            long_p,
                            config,
                            first,
                            last,
                            args,
                            opt.names_array[0],
                            fail);
                        ++positionals_seen;
                        options_seen[i] = seen_positional;
                        valid_positional = true;
                        break;
                    }
                }

                if (!valid_positional)
                    fail(detail::parse_option_error::unknown_arg, token);
            }

            // partial sets of positionals are ok when deserializing
            if (positionals_seen < num_positionals && !deserializing) {
                auto it = std::ranges::find(options_seen, unseen_positional);
                int const idx = it - options_seen.begin();
                template for (int i = 0; auto const & o : options)
                {
                    if (i++ == idx) {
                        std::string name;
                        if (config.to_placeholder)
                            name = config.to_placeholder(o.names_array[0]);
                        else
                            name = o.names_array[0];
                        fail(
                            detail::parse_option_error::missing_positional,
                            name);
                    }
                }
            }

            if (remainder_opt && first != last) {
                template for (auto const & o : options)
                {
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
                auto & member = s->*MemberPtr;
                if constexpr (requires {
                                  member.emplace_back(std::move(_attr(ctx)));
                              }) {
                    member.emplace_back(std::move(_attr(ctx)));
                } else {
                    member = std::move(_attr(ctx));
                }
            };
        }

        inline parser::rule<struct string_parser, std::string> const s_rule =
            "string";
        auto const s_rule_action = [](auto & ctx) { _val(ctx) = _attr(ctx); };
        inline auto const s_rule_def = (*parser::char_)[s_rule_action];
        inline parser::rule<struct path_parser, std::filesystem::path> const
            p_rule = "path";
        auto const p_rule_action = [](auto & ctx) {
            std::u8string_view u8_sv(
                reinterpret_cast<char8_t const *>(_attr(ctx).data()),
                _attr(ctx).size());
            _val(ctx) = u8_sv;
        };
        inline auto const p_rule_def = (*parser::char_)[p_rule_action];
        BOOST_PARSER_DEFINE_RULES(s_rule, p_rule);

        template<typename Struct, typename T, auto MemberPtr>
        constexpr auto parser_for_arg_impl()
        {
            auto action = v2_dtl::action_for_arg<Struct, T, MemberPtr>();
            if constexpr (v2_dtl::is_optional(^^T)) {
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
            } else if constexpr (std::is_same_v<T, std::filesystem::path>) {
                return p_rule[action];
            } else if constexpr (sequence_container<T>) {
                return v2_dtl::parser_for_arg_impl<
                    Struct,
                    std::ranges::range_value_t<T>,
                    MemberPtr>();
            } else if constexpr (v2_dtl::is_valid_custom_arg_parser<T>()) {
                return custom_argument_parser_for<T>[action];
            } else {
                return s_rule[action];
            }
        }

        template<typename Struct, typename T, auto MemberPtr>
        constexpr auto parser_for_arg(auto & globals)
        {
            return boost::parser::with_globals(
                v2_dtl::parser_for_arg_impl<Struct, T, MemberPtr>(), globals);
        }

        // TODO: Check names for characters '[', ']', '{', and '}', not just
        // ' '.
        consteval void check_names_for_spaces(
            std::string_view annotation_name, char const * names)
        {
            auto const view = names_view(names);
            for (auto const name_ : view) {
                std::string_view const name(name_);
                if (std::ranges::contains(name, ' ')) {
                    char const * msg = v2_dtl::to_static_string(
                        annotation_name,
                        " annotation to member includes name '",
                        name,
                        "' which contains spaces (' ').");
                    BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                }
            }
        };

        inline std::string_view program_name(std::string_view argv0)
        {
            auto first = std::ranges::find_last(argv0, fs_sep).begin();
            if (first == argv0.end())
                return argv0;
            ++first;
            auto const last = argv0.end();
            if (first == last)
                return std::string_view();
            return std::string_view(&*first, last - first);
        }

        // TODO: In optionals, check that at most one name in .names is
        // missing the short/long prefix.  This must happen at runtime, in
        // _v2_dtl_parse and _v2_dtl_print_help_string.  Consider making this
        // check toggle-able via config.

        consteval std::meta::token_sequence inject_members_impl(
            std::meta::info this_struct,
            help_string_function_type help_string_func)
        {
            // clang-format off
            auto commands_tokens = std::meta::list_builder(^^{ , });
            auto groups_tokens = std::meta::list_builder(^^{ , });
            auto options_tokens = std::meta::list_builder(^^{ , });

            auto short_prefix_parser_tokens = std::meta::list_builder(^^{ | });
            auto long_prefix_parser_tokens = std::meta::list_builder(^^{ | });
            auto parsers_tokens = std::meta::list_builder(^^{ , });

            auto parse_tokens = ^^{
              // clang-format on
              template<typename Args>
              void _v2_dtl_parse(
                  Args && args,
                  std::string_view program_desc,
                  std::ostream & out,
                  std::ostream & err,
                  boost::program_options_2::configuration const & config)
              {
                  namespace po2 = boost::program_options_2;

                  constexpr auto options = _v2_dtl_get_options();
                  constexpr auto commands = _v2_dtl_get_commands();
                  auto parsers = _v2_dtl_get_parsers();
                  auto short_p = boost::parser::with_globals(
                      _v2_dtl_get_short_prefix_parser(),
                      _v2_dtl_parser_globals);
                  auto long_p = boost::parser::with_globals(
                      _v2_dtl_get_long_prefix_parser(), _v2_dtl_parser_globals);

                  po2::commands_seen_vec commands_seen;
                  auto first = args.begin();
                  auto const last = args.end();

                  // This dance is here to support the case where the values
                  // returned by args are temporaries -- args may have an
                  // underlying proxy iterator.
                  std::string const argv0_str(*first);
                  std::string_view argv0 = argv0_str;

                  _v2_dtl_parser_globals = {};
                  _v2_dtl_parser_globals.s = this;
                  _v2_dtl_parser_globals.config = &config;

                  po2::v2_dtl::parse_options_into<_v2_dtl_exclusive_groups>(
                      *this,
                      options,
                      commands,
                      parsers,
                      short_p,
                      long_p,
                      _v2_dtl_parser_globals,
                      config,
                      false,
                      argv0,
                      program_desc,
                      first,
                      last,
                      true,
                      commands_seen,
                      out,
                      err,
                      [&, this](std::ostream & os) {
                          _v2_dtl_print_help_string(
                              config, os, argv0, program_desc, commands_seen);
                      });

                  _v2_dtl_parser_globals = {};
                  // clang-format off
                }
            };
            auto data_member_tokens = ^^{};
            auto print_help_tokens = ^^{};
            if (help_string_func) {
                print_help_tokens = ^^{
                  // clang-format on
                  void _v2_dtl_print_help_string(
                      boost::program_options_2::configuration const & config,
                      std::ostream & os,
                      std::string_view,
                      std::string_view,
                      boost::program_options_2::commands_seen_vec const &
                          commands_seen)
                  {
                      os << $help_string_func(config, commands_seen);
                  }
                  // clang-format off
                };
            } else {
                print_help_tokens = ^^{
                  // clang-format on
                  void _v2_dtl_print_help_string(
                      boost::program_options_2::configuration const & config,
                      std::ostream & os,
                      std::string_view argv0,
                      std::string_view desc,
                      boost::program_options_2::commands_seen_vec const &
                          commands_seen) const
                  {
                      constexpr auto options = _v2_dtl_get_options();
                      constexpr auto commands = _v2_dtl_get_commands();
                      namespace po2 = boost::program_options_2;

                      std::string str;
                      str += po2::v2_dtl::print_help_synopsis<$this_struct>(
                          options,
                          commands,
                          config,
                          po2::v2_dtl::program_name(argv0),
                          desc,
                          commands_seen);
                      str +=
                          po2::v2_dtl::print_help_post_synopsis<$this_struct>(
                              options,
                              commands,
                              config,
                              argv0,
                              commands_seen,
                              _v2_dtl_groups);
                      for (auto const & range :
                           boost::text::bidirectional_subranges(
                               str | boost::text::as_utf32)) {
                          os << (range | boost::text::as_utf8);
                      }
                  }
                  // clang-format off
                };
            }
            auto print_response_file_tokens = ^^{};
            auto print_json_response_file_tokens = ^^{};
            // clang-format on

            int num_commands = 0;
            int num_groups = 0;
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
                this_struct, std::meta::access_context::current());
            for (std::meta::info m : members) {
                auto const m_type = type_of(m);
                auto const m_name = identifier_of(m);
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

                auto const make_names_array_tokens =
                    [&](std::string_view names,
                        std::vector<char const*> & names_vec,
                        bool cmd = false) {
                        if (cmd) {
                            std::string const names_str(
                                std::from_range, names | text::as_utf8);
                            char const * str =
                                v2_dtl::to_static_string(names_str);
                            return ^^{
                                std::array<char const *, 1>{$str}
                            };
                        }

                        auto const num_names =
                            std::ranges::count(names, ',') + 1;

                        auto values = std::meta::list_builder(^^{ , });
                        if (names.empty()) {
                            std::string const names_str(
                                std::from_range,
                                m_name | text::as_utf8);
                            std::string rewrite;
                            if (optional)
                                rewrite = v2_dtl::to_kabob_case(names_str);
                            else
                                rewrite = v2_dtl::print_uppercase(names_str);
                            char const * str =
                                v2_dtl::to_static_string(rewrite);
                            names_vec.push_back(str);
                            values += ^^{ $str };
                        } else {
                            auto const view = names_view(names);
                            for (auto name : view) {
                                char const * str = nullptr;
                                if (name.empty()) {
                                    std::string const name_str(
                                        std::from_range,
                                        m_name | text::as_utf8);
                                    std::string const as_kabob =
                                        v2_dtl::to_kabob_case(name_str);
                                    str = v2_dtl::to_static_string(as_kabob);
                                } else {
                                    std::string const name_str(
                                        std::from_range,
                                        std::string_view(name) | text::as_utf8);
                                    str = v2_dtl::to_static_string(name_str);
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
                    auto const names_array =
                        make_names_array_tokens(names, names_vec);

                    // wrapped option
                    auto const get_repeatable = extract<v2_dtl::get_repeatable_type>(
                        substitute(^^v2_dtl::get_repeatable, {constant_of(a)}));
                    int const repeatable = get_repeatable();
                    options_tokens += ^^{
                        po2::v2_dtl::option_wrapper<
                            ${type_of(a)}, $m_type,
                            & $this_struct :: ${std::meta::id(m_name)},
                            $optional, $has_init, $repeatable, $names_array, $excls>{
                            ${constant_of(a)},
                            ${std::meta::str_lit(m_name)},
                            $current_group}
                    };

                    auto const get_args = extract<v2_dtl::get_args_type>(
                        substitute(^^v2_dtl::get_args, {constant_of(a)}));
                    int const args = get_args();

                    // components of long and short name parsers, plus arg parser
                    if (optional) {
                        for (auto name : names_vec) {
                            short_prefix_parser_tokens += ^^{
                                po2::v2_dtl::single_name_parser<
                                    po2::v2_dtl::prefix::short_, $option_idx, $name>()
                            };
                            long_prefix_parser_tokens += ^^{
                                po2::v2_dtl::single_name_parser<
                                    po2::v2_dtl::prefix::long_, $option_idx, $name>()
                            };
                        }
                    } else {
                        if (std::ranges::contains(names, ',')) {
                            char const * msg = v2_dtl::to_static_string(
                                "Positional/non-optional option applied to member ",
                                m_name,
                                " has name '",
                                names,
                                "' containing commas (',').");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
                        if (args < 0 && args != v2_dtl::one_or_more) {
                            char const * msg = v2_dtl::to_static_string(
                                "Positional/non-optional option applied to member ",
                                m_name,
                                " must take at least one argument.");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
                    }

                    if (args) {
                        parsers_tokens += ^^{
                            po2::v2_dtl::parser_for_arg<
                                $this_struct, $m_type,
                                & $this_struct :: ${std::meta::id(m_name)}>(
                                _v2_dtl_parser_globals)
                        };
                    } else {
                        parsers_tokens += ^^{ boost::parser::eps };
                    }
                };
                // clang-format on

                std::string primary_annotation;
                auto const set_primary_annotation = [&](std::string name) {
                    if (!primary_annotation.empty()) {
                        char const * msg = v2_dtl::to_static_string(
                            identifier_of(this_struct),
                            ": Multiple primary annotations (at least '",
                            primary_annotation,
                            "' and '",
                            name,
                            "') found for member '",
                            m_name,
                            "'.");
                        BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                    }
                    primary_annotation = std::move(name);
                };

                apply_to_excl_groups(m);
                std::vector<int> m_exclusive_groups;
                auto const populate_exclusive_groups = [&] {
                    for (auto && [i, g] : excl_groups | std::views::enumerate) {
                        auto const it = std::ranges::lower_bound(
                            g.members,
                            m_name,
                            std::ranges::less{},
                            &std::pair<std::string, std::meta::info>::first);
                        if (it != g.members.end() && it->first == m_name) {
                            if (!optional) {
                                char const * msg = v2_dtl::to_static_string(
                                    "mutually_exclusive_with() applies to or "
                                    "names non-optional member '",
                                    m_name,
                                    "'.");
                                BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                            }
                            m_exclusive_groups.push_back(i);
                        }
                    }
                };
                populate_exclusive_groups();

                auto const annotations = annotations_of(m);
                if (std::ranges::find_if(annotations, [](auto a) {
                        auto const a_type = type_of(a);
                        return a_type == ^^v2_dtl::flag ||
                               a_type == ^^v2_dtl::version ||
                               a_type == ^^v2_dtl::response_file;
                    }) != annotations.end()) {
                    optional = true;
                }

                for (std::meta::info a : annotations) {
                    if (type_of(a) == ^^v2_dtl::group) {
                        groups_tokens += ^^{
                          $ { constant_of(a) }
                        };
                        current_group = num_groups;
                        ++num_groups;
                        auto const as_group = extract<v2_dtl::group>(a);
                        if (as_group.name == "") {
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(
                                "Group has no name.");
                        }
                        if (!primary_annotation.empty()) {
                            char const * msg = v2_dtl::to_static_string(
                                "group(\"",
                                as_group.name,
                                "\") specified after ",
                                primary_annotation,
                                "(...); group() must come first.");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
                        BOOST_PROGRAM_OPTIONS_2_ANNOTATION("group()");
                    } else if (type_of(a) == ^^v2_dtl::close_group) {
                        current_group = -1;
                        BOOST_PROGRAM_OPTIONS_2_ANNOTATION("close_group()");
                    } else if (type_of(a) == ^^v2_dtl::mutex_group) {
                        auto as_mutex_group = extract<v2_dtl::mutex_group>(a);
                        excl_groups.emplace_back(m, std::move(as_mutex_group));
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
                                "exclusive with itself.");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
                        auto const nonuniques = std::ranges::unique(
                            excl_groups.back().members,
                            std::ranges::equal_to{},
                            &std::pair<std::string, std::meta::info>::first);
                        if (!nonuniques.empty()) {
                            char const * msg = v2_dtl::to_static_string(
                                "mutually_exclusive_with() specified on "
                                "member '",
                                m_name,
                                "' contains duplicates.");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
                        apply_to_excl_groups(m);
                        populate_exclusive_groups();
                    } else if (v2_dtl::is_opt(type_of(a))) {
                        auto const opt_members = std::meta::members_of(
                            type_of(a), std::meta::access_context::current());
                        std::meta::info choice_type = dealias(opt_members[0]);
                        // clang-format off
                        if ((choice_type != ^^no_value) &&
                            !is_assignable_type(m_type, choice_type) &&
                            !v2_dtl::satisfies(
                                ^^v2_dtl::can_emplace_back,
                                {m_type, choice_type})) {
                            // clang-format on
                            char const * msg = v2_dtl::to_static_string(
                                "Choices (of type '",
                                display_string_of(choice_type),
                                "') specified for 'opt()' annotation are not "
                                "assignable to or emplacable into associated "
                                "member '",
                                m_name,
                                "' (of type '",
                                display_string_of(m_type),
                                "').");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
                        add_option(a, m_exclusive_groups);
                        set_primary_annotation("opt");
                        BOOST_PROGRAM_OPTIONS_2_ANNOTATION("opt()");
                    } else if (type_of(a) == ^^v2_dtl::flag) {
                        auto const as_flag = extract<v2_dtl::flag>(a);
                        if (!as_flag.repeatable && m_type != ^^bool) {
                            char const * msg = v2_dtl::to_static_string(
                                "flag() annotation applied to non-boolean "
                                "member '",
                                m_name,
                                "'.");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
                        if (as_flag.repeatable && !has_init) {
                            char const * msg = v2_dtl::to_static_string(
                                "counted_flag() annotation applied to "
                                "member '",
                                m_name,
                                "', but '",
                                m_name,
                                "' has no initializer.");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
                        if (as_flag.repeatable && !is_integral_type(m_type)) {
                            char const * msg = v2_dtl::to_static_string(
                                "counted_flag() annotation applied to "
                                "member '",
                                m_name,
                                "' of non-integral type.");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
                        add_option(a, m_exclusive_groups);
                        set_primary_annotation("flag");
                        BOOST_PROGRAM_OPTIONS_2_ANNOTATION("flag()");
                    } else if (type_of(a) == ^^v2_dtl::remainder) {
                        if (!v2_dtl::is_sequence_container<^^std::string>(
                                m_type) &&
                            (m_type != dealias(^^std::string))) {
                            char const * msg = v2_dtl::to_static_string(
                                "remainder() annotation applied to member '",
                                m_name,
                                "', but '",
                                m_name,
                                "' is not a 'std::string' nor a sequence "
                                "container of 'std::string's.");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
                        add_option(a, m_exclusive_groups);
                        set_primary_annotation("remainder");
                        BOOST_PROGRAM_OPTIONS_2_ANNOTATION("remainder()");
                    } else if (type_of(a) == ^^v2_dtl::version) {
                        if ((m_type != dealias(^^std::string)) &&
                            (m_type != dealias(^^std::string_view))) {
                            char const * msg = v2_dtl::to_static_string(
                                "version() annotation applied to member '",
                                m_name,
                                "', but '",
                                m_name,
                                "' is not a 'std::string' nor a "
                                "'std::string_view.");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
                        if (!has_init) {
                            char const * msg = v2_dtl::to_static_string(
                                "version() annotation applied to member '",
                                m_name,
                                "', but '",
                                m_name,
                                "' has no initializer.");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
                        add_option(a, m_exclusive_groups);
                        set_primary_annotation("version");
                        BOOST_PROGRAM_OPTIONS_2_ANNOTATION("version()");
#if 0
                    } else if (type_of(a) == ^^v2_dtl::help) {
                        // clang-format off
                        auto const get_help_string_func =
                            extract<v2_dtl::get_help_string_func_type>(
                                substitute(
                                    ^^v2_dtl::get_help_string_func,
                                    {constant_of(a)}));
                        // clang-format on
                        help_string_function_type const help_string =
                            get_help_string_func();
                        if (help_string) {
                            print_help_tokens = ^^{
                              void _v2_dtl_print_help_string(
                                  boost::program_options_2::
                                      configuration const & config,
                                  std::ostream & os,
                                  std::string_view,
                                  std::string_view,
                                  boost::program_options_2::
                                      commands_seen_vec const & commands_seen)
                              {
                                  os << $help_string(config, commands_seen);
                              }
                            };
                        }
                        help_specified = true;
                        add_option(a, m_exclusive_groups);
                        set_primary_annotation("help");
                        BOOST_PROGRAM_OPTIONS_2_ANNOTATION("help()");
#endif
                    } else if (type_of(a) == ^^v2_dtl::response_file) {
                        if ((m_type != dealias(^^std::string)) &&
                            (m_type != dealias(^^std::filesystem::path))) {
                            char const * msg = v2_dtl::to_static_string(
                                "response_file() annotation applied to member "
                                "'",
                                m_name,
                                "', but '",
                                m_name,
                                "' is not a 'std::string' nor a "
                                "'std::filesystem::path.");
                            BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                        }
                        add_option(a, m_exclusive_groups);
                        set_primary_annotation("response_file");
                        BOOST_PROGRAM_OPTIONS_2_ANNOTATION("response_file()");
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
                            m_name,
                            " contains some alternative types that are "
                            "annotated as 'command(...)', and some that are "
                            "not.");
                        BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                    }
                    if (num_commands) {
                        for (auto const type : alternatives) {
                            auto const a = v2_dtl::command_annotation_of(type);
                            // clang-format off
                            auto const get_names =
                                extract<v2_dtl::get_names_type>(substitute(
                                    ^^v2_dtl::get_names,
                                    {constant_of(a)}));
                            std::string_view names = get_names();
                            std::vector<char const *> names_vec;
                            auto const names_array =
                                make_names_array_tokens(names, names_vec, true);
                            commands_tokens += ^^{
                                po2::v2_dtl::option_wrapper<
                                    ${type_of(a)}, $type,
                                    & $this_struct :: ${std::meta::id(m_name)},
                                    true, false, false, $names_array,
                                    std::array<int, 0>{}>{
                                    ${constant_of(a)},
                                    ${std::meta::str_lit(m_name)},
                                    -1}
                            };
                            // clang-format on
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
                            identifier_of(this_struct),
                            " that does not exist.");
                        BOOST_PROGRAM_OPTIONS_2_CONSTEVAL_ERROR(msg);
                    }
                }
            }

            data_member_tokens += ^^{
              static constexpr int _v2_dtl_exclusive_groups =
                  ${excl_groups.size()};
              static constexpr std::
                  array<boost::program_options_2::v2_dtl::group, $num_groups>
                      _v2_dtl_groups{{$groups_tokens}};
              boost::program_options_2::v2_dtl::parser_globals<$this_struct>
                  _v2_dtl_parser_globals;
            };

            auto get_options_tokens = ^^{
              static constexpr auto _v2_dtl_get_options()
              {
                  namespace po2 = boost::program_options_2;
                  return std::tuple($options_tokens);
              }
            };

            auto get_commands_tokens = ^^{
              static constexpr auto _v2_dtl_get_commands()
              {
                  namespace po2 = boost::program_options_2;
                  return std::tuple($commands_tokens);
              }
            };

            if (short_prefix_parser_tokens.empty())
                short_prefix_parser_tokens += ^^{
                  boost::parser::eps
                };
            auto get_short_prefix_parser_tokens = ^^{
              static auto _v2_dtl_get_short_prefix_parser()
              {
                  namespace po2 = boost::program_options_2;
                  return $short_prefix_parser_tokens;
              }
            };

            if (long_prefix_parser_tokens.empty())
                long_prefix_parser_tokens += ^^{
                  boost::parser::eps
                };
            auto get_long_prefix_parser_tokens = ^^{
              static auto _v2_dtl_get_long_prefix_parser()
              {
                  namespace po2 = boost::program_options_2;
                  return $long_prefix_parser_tokens;
              }
            };

            auto get_parsers_tokens = ^^{
              auto _v2_dtl_get_parsers()
              {
                  namespace po2 = boost::program_options_2;
                  return std::make_tuple($parsers_tokens);
              }
            };

            // clang-format off
            auto public_tokens = ^^{ public: };
            // clang-format on

            return public_tokens + data_member_tokens + get_options_tokens +
                   get_commands_tokens + get_long_prefix_parser_tokens +
                   get_short_prefix_parser_tokens + get_parsers_tokens +
                   print_help_tokens + parse_tokens +
                   print_response_file_tokens + print_json_response_file_tokens;
        }

        struct cli
        {
            consteval std::meta::token_sequence
            inject_members(std::meta::info this_struct) const
            {
                return v2_dtl::inject_members_impl(
                    this_struct, help_string_func);
            }

            consteval auto
            with_help_func(help_string_function_type help_string_func) const
            {
                auto retval = *this;
                retval.help_string_func = help_string_func;
                return retval;
            }

            help_string_function_type help_string_func = nullptr;
        };

        consteval std::meta::token_sequence
        command::inject_members(std::meta::info this_struct) const
        {
            return v2_dtl::inject_members_impl(this_struct, nullptr);
        }
    }
    inline constexpr v2_dtl::cli cli;

    constexpr v2_dtl::args_t args(int n) { return {n}; }

    /** The constant used to specify that an option takes an optional
        arguments. */
    constexpr v2_dtl::args_t zero_or_one_args = args(v2_dtl::zero_or_one);
    /** The constant used to specify that an option takes zero or more
        arguments. */
    constexpr v2_dtl::args_t zero_or_more_args = args(v2_dtl::zero_or_more);
    /** The constant used to specify that an option takes one or more
        arguments. */
    constexpr v2_dtl::args_t one_or_more_args = args(v2_dtl::one_or_more);

    consteval v2_dtl::group group(char const * name) { return {name}; }
    consteval v2_dtl::close_group close_group() { return {}; }

    template<v2_dtl::c_string... Ts>
    consteval v2_dtl::mutex_group
    mutually_exclusive_with(char const * arg0, Ts &&... args)
    {
        return v2_dtl::mutex_group{{arg0, args...}};
    }

    consteval v2_dtl::command
    command(char const * names, char const * desc = "")
    {
        v2_dtl::check_names_for_spaces("command", names);
        return {names, desc};
    }

    consteval v2_dtl::opt<> opt(char const * names, char const * help_text)
    {
        v2_dtl::check_names_for_spaces("opt", names);
        return {names, help_text};
    }
    consteval v2_dtl::opt<> opt(char const * help_text)
    {
        return program_options_2::opt("", help_text);
    }

    consteval v2_dtl::opt<>
    repeatable_opt(char const * names, char const * help_text)
    {
        v2_dtl::check_names_for_spaces("repeatable_opt", names);
        return {names, help_text, 1, true};
    }
    consteval v2_dtl::opt<> repeatable_opt(char const * help_text)
    {
        return program_options_2::repeatable_opt("", help_text);
    }

    template<typename... Choices>
        requires v2_dtl::formattable_all_same<Choices...>
    consteval auto
    opt(char const * names,
        char const * help_text,
        v2_dtl::args_t args,
        Choices... choices)
    {
        v2_dtl::check_names_for_spaces("opt", names);
        return v2_dtl::
            opt<sizeof...(Choices), v2_dtl::choice_type_t<Choices...>>{
                names, help_text, args.value, false, {{std::move(choices)...}}};
    }
    template<typename... Choices>
        requires v2_dtl::formattable_all_same<Choices...>
    consteval auto
    opt(char const * help_text, v2_dtl::args_t args, Choices... choices)
    {
        return program_options_2::opt(
            "", help_text, args, std::move(choices)...);
    }

    template<typename... Choices>
        requires v2_dtl::formattable_all_same<Choices...>
    consteval auto repeatable_opt(
        char const * names,
        char const * help_text,
        v2_dtl::args_t args,
        Choices... choices)
    {
        v2_dtl::check_names_for_spaces("repeatable_opt", names);
        return v2_dtl::
            opt<sizeof...(Choices), v2_dtl::choice_type_t<Choices...>>{
                names, help_text, args.value, true, {{std::move(choices)...}}};
    }
    template<typename... Choices>
        requires v2_dtl::formattable_all_same<Choices...>
    consteval auto repeatable_opt(
        char const * help_text, v2_dtl::args_t args, Choices... choices)
    {
        return program_options_2::opt(
            "", help_text, args, std::move(choices)...);
    }

    consteval v2_dtl::remainder
    remainder(char const * names, char const * help_text)
    {
        v2_dtl::check_names_for_spaces("remainder", names);
        return {names, help_text};
    }
    consteval v2_dtl::remainder remainder(char const * help_text)
    {
        return {"", help_text};
    }

    consteval v2_dtl::flag flag(char const * names, char const * help_text)
    {
        v2_dtl::check_names_for_spaces("flag", names);
        return {names, help_text};
    }
    consteval v2_dtl::flag flag(char const * help_text)
    {
        return {"", help_text};
    }

    consteval v2_dtl::flag
    counted_flag(char const * names, char const * help_text)
    {
        v2_dtl::check_names_for_spaces("counted_flag", names);
        return {names, help_text, true};
    }
    consteval v2_dtl::flag counted_flag(char const * help_text)
    {
        return {"", help_text, true};
    }

    consteval v2_dtl::version version(
        char const * names = "--version,-v",
        char const * help_text = "{version_description}")
    {
        v2_dtl::check_names_for_spaces("version", names);
        return {names, help_text};
    }

    consteval v2_dtl::response_file response_file(
        char const * names,
        char const * help_text = "{response_file_description}")
    {
        v2_dtl::check_names_for_spaces("response_file", names);
        return {names, help_text};
    }

    template<typename T>
    inline constexpr bool is_character_v =
        std::is_same_v<T, char> || std::is_same_v<T, wchar_t> ||
        std::is_same_v<T, char8_t> || std::is_same_v<T, char16_t> ||
        std::is_same_v<T, char32_t>;

    template<typename T>
    concept character = is_character_v<std::remove_const_t<T>>;

    template<std::ranges::forward_range Args>
        requires std::ranges::view<Args>
    struct parse_command_line
    {
        parse_command_line(
            Args args,
            std::string_view program_desc,
            std::optional<configuration const &> config = std::nullopt) :
            args_(std::move(args)),
            program_desc_(program_desc),
            out_(&std::cout),
            err_(&std::cerr),
            config_(config)
        {}

        parse_command_line(
            Args args,
            std::string_view program_desc,
            std::ostream & out,
            std::ostream & err,
            std::optional<configuration const &> config = std::nullopt) :
            args_(std::move(args)),
            program_desc_(program_desc),
            out_(&out),
            err_(&err),
            config_(config)
        {}

        template<character Char>
        parse_command_line(
            int argc,
            Char ** argv,
            std::string_view program_desc,
            std::optional<configuration const &> config = std::nullopt) :
            args_(arg_view(argc, argv)),
            program_desc_(program_desc),
            out_(&std::cout),
            err_(&std::cerr),
            config_(config)
        {}

        template<character Char>
        parse_command_line(
            int argc,
            Char ** argv,
            std::string_view program_desc,
            std::ostream & out,
            std::ostream & err,
            std::optional<configuration const &> config = std::nullopt) :
            args_(arg_view(argc, argv)),
            program_desc_(program_desc),
            out_(&out),
            err_(&err),
            config_(config)
        {}

        parse_command_line(parse_command_line const &) = delete;
        parse_command_line & operator=(parse_command_line const &) = delete;

        template<typename Struct>
            requires std::is_class_v<Struct>
        operator Struct() &&
        {
            configuration const default_config = {};

            configuration const * strs = nullptr;
            if (config_) {
                strs = &*config_;
            } else {
                strs = &default_config;
                v2_dtl::find_associated_config<^^Struct>(strs);
            }
            Struct retval;
            retval._v2_dtl_parse(args_, program_desc_, *out_, *err_, *strs);
            return retval;
        }

        Args args_;
        std::string_view program_desc_;
        std::ostream * out_;
        std::ostream * err_;
        std::optional<configuration const &> config_;
    };

    template<typename T>
    concept utf8_string_view_range =
        std::ranges::forward_range<T> &&
        std::
            convertible_to<std::ranges::range_reference_t<T>, std::string_view>;

    template<utf8_string_view_range R>
    parse_command_line(
        R &&,
        std::string_view,
        std::optional<configuration const &> = std::nullopt)
        -> parse_command_line<std::ranges::views::all_t<R>>;

    template<utf8_string_view_range R>
    parse_command_line(
        R &&,
        std::string_view,
        std::ostream &,
        std::ostream &,
        std::optional<configuration const &> = std::nullopt)
        -> parse_command_line<std::ranges::views::all_t<R>>;

    template<typename Char>
    parse_command_line(
        int,
        Char **,
        std::string_view,
        std::optional<configuration const &> = std::nullopt)
        -> parse_command_line<arg_view<Char>>;

    template<typename Char>
    parse_command_line(
        int,
        Char **,
        std::string_view,
        std::ostream &,
        std::ostream &,
        std::optional<configuration const &> = std::nullopt)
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
