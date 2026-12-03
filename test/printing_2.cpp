// Copyright (C) 2026 T. Zachary Laine
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
#define BOOST_PROGRAM_OPTIONS_2_TESTING
#include <boost/program_options_2/parse_command_line_2.hpp>

#include <gtest/gtest.h>


namespace po2 = boost::program_options_2;
using sv = std::string_view;

#if 0
TEST(printing, detail_print_uppercase)
{
    {
        auto const result = po2::v2_dtl::print_uppercase(
            std::string_view("this should end up screaming."));
        EXPECT_EQ(result, "THIS SHOULD END UP SCREAMING.");
    }
    {
        auto const result = po2::v2_dtl::print_uppercase(std::string_view(
            "This should scream, too, but it needs to be really, really "
            "long so that it overflows the side-buffer size, and so has to "
            "be done in multiple chunks.  Fingers crossed!  And, once "
            "again: This should scream, too, but it needs to be really, "
            "really long so that it overflows the side-buffer size, and so "
            "has to be done in multiple chunks.  Fingers crossed!"));
        EXPECT_EQ(
            result,
            "THIS SHOULD SCREAM, TOO, BUT IT NEEDS TO BE REALLY, REALLY "
            "LONG SO THAT IT OVERFLOWS THE SIDE-BUFFER SIZE, AND SO HAS TO "
            "BE DONE IN MULTIPLE CHUNKS.  FINGERS CROSSED!  AND, ONCE "
            "AGAIN: THIS SHOULD SCREAM, TOO, BUT IT NEEDS TO BE REALLY, "
            "REALLY LONG SO THAT IT OVERFLOWS THE SIDE-BUFFER SIZE, AND SO "
            "HAS TO BE DONE IN MULTIPLE CHUNKS.  FINGERS CROSSED!");
    }
}

TEST(printing, detail_names_view)
{
    {
        auto const v = po2::v2_dtl::names_view("");
        EXPECT_EQ(std::ranges::distance(v), 0);
    }
    {
        auto const v = po2::v2_dtl::names_view("blah");
        EXPECT_EQ(std::ranges::distance(v), 1);
        EXPECT_EQ(std::string_view(*v.begin()), "blah");
    }
    {
        auto const v = po2::v2_dtl::names_view("-b,--blah");
        EXPECT_EQ(std::ranges::distance(v), 2);
        EXPECT_EQ(std::string_view(*v.begin()), "-b");
        EXPECT_EQ(std::string_view(*std::next(v.begin())), "--blah");
    }
    {
        auto const v = po2::v2_dtl::names_view(",--blah");
        EXPECT_EQ(std::ranges::distance(v), 2);
        EXPECT_EQ(std::string_view(*v.begin()), "");
        EXPECT_EQ(std::string_view(*std::next(v.begin())), "--blah");
    }
    {
        auto const v = po2::v2_dtl::names_view("-b,,--blah");
        EXPECT_EQ(std::ranges::distance(v), 3);
        EXPECT_EQ(std::string_view(*v.begin()), "-b");
        EXPECT_EQ(std::string_view(*std::next(v.begin(), 1)), "");
        EXPECT_EQ(std::string_view(*std::next(v.begin(), 2)), "--blah");
    }
    {
        auto const v = po2::v2_dtl::names_view("--blah,");
        EXPECT_EQ(std::ranges::distance(v), 2);
        EXPECT_EQ(std::string_view(*v.begin()), "--blah");
        EXPECT_EQ(std::string_view(*std::next(v.begin())), "");
    }
}

template<
    typename MemberType,
    bool Optional,
    bool HasDefault,
    bool Repeatable,
    auto Names = std::array<char const *, 0>{},
    auto ExclusiveGroups = std::array<int, 0>{},
    typename Option>
constexpr auto make_option(Option const & option, int group = -1)
{
    return po2::v2_dtl::option_wrapper<
        Option,
        MemberType,
        0,
        Optional,
        HasDefault,
        Repeatable,
        Names,
        ExclusiveGroups>{option, "", group};
}

constexpr char const * blah_str = "blah";
constexpr char const * foo_str = "foo";

constexpr char const * dash_blah_str = "--blah";
constexpr char const * b_str = "-b";

constexpr char const * dash_config_str = "--config";
constexpr char const * c_str = "-c";

constexpr char const * dash_foo_str = "--foo";
constexpr char const * f_str = "-f";

constexpr char const * version_str = "--version";
constexpr char const * v_str = "-v";

constexpr char const * help_str = "--help";
constexpr char const * h_str = "-h";

constexpr char const * ayuda_str = "--ayuda";
constexpr char const * a_str = "-a";

constexpr char const * dash_bar_str = "--bar";
constexpr char const * dash_baz_str = "--baz";

TEST(printing, detail_print_args)
{
    {
        auto const result = po2::v2_dtl::print_args(
            sv("foo"),
            make_option<
                int,
                false,
                false,
                false,
                std::array<char const *, 1>{foo_str}>(po2::opt("foo", "")),
            po2::configuration{},
            true);
        EXPECT_EQ(result, " FOO");
    }
    {
        auto const result = po2::v2_dtl::print_args(
            sv("foo"),
            make_option<
                std::vector<int>,
                false,
                false,
                false,
                std::array<char const *, 1>{foo_str}>(
                po2::opt("foo", "", po2::args(2))),
            po2::configuration{},
            true);
        EXPECT_EQ(result, " FOO FOO");
    }
    {
        auto const result = po2::v2_dtl::print_args(
            sv("foo"),
            make_option<
                std::vector<int>,
                false,
                false,
                false,
                std::array<char const *, 1>{foo_str}>(
                po2::opt("foo", "", po2::one_or_more_args)),
            po2::configuration{},
            false);
        EXPECT_EQ(result, "FOO ...");
    }
    {
        auto const result = po2::v2_dtl::print_args(
            sv("foo"),
            make_option<
                std::vector<int>,
                false,
                false,
                false,
                std::array<char const *, 1>{foo_str}>(
                po2::opt("foo", "", po2::args(2))
                    .with_arg_display_string("bar")),
            po2::configuration{},
            true);
        EXPECT_EQ(result, " bar bar");
    }
    {
        auto const result = po2::v2_dtl::print_args(
            sv("foo"),
            make_option<
                std::vector<int>,
                false,
                false,
                false,
                std::array<char const *, 1>{foo_str}>(
                po2::opt("foo", "", po2::one_or_more_args)
                    .with_arg_display_string("bar")),
            po2::configuration{},
            false);
        EXPECT_EQ(result, "bar ...");
    }
}

struct my_int
{
    my_int() = default;
    my_int(int i) : value_(i) {}
    int value_;
};

TEST(printing, print_optional_option)
{
    po2::configuration const config;

    // no defaults
    {
        auto const o = make_option<
            int,
            true,
            false,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", ""));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-b B]");
    }
    {
        auto const o = make_option<
            std::vector<int>,
            true,
            false,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", "", po2::args(2)));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-b B B]");
    }
    {
        auto const o = make_option<
            std::vector<int>,
            true,
            false,
            false,
            std::array<char const *, 1>{dash_blah_str}>(
            po2::opt("--blah", "", po2::zero_or_one_args));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [--blah [BLAH]]");
    }
    {
        auto const o = make_option<
            std::vector<int>,
            true,
            false,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", "", po2::zero_or_more_args));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-b [B ...]]");
    }
    {
        auto const o = make_option<
            std::vector<int>,
            true,
            false,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", "", po2::one_or_more_args));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-b B ...]");
    }

    // printable choices
    {
        auto const o = make_option<
            int,
            true,
            false,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", "", po2::args(1), 1, 2, 3));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-b {1,2,3}]");
    }
    {
        auto const o = make_option<
            std::vector<int>,
            true,
            false,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", "", po2::args(2), 1, 2, 3));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-b {1,2,3} {1,2,3}]");
    }
    {
        auto const o = make_option<
            std::vector<int>,
            true,
            false,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", "", po2::zero_or_one_args, 1, 2, 3));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-b [{1,2,3}]]");
    }
    {
        auto const o = make_option<
            std::vector<int>,
            true,
            false,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", "", po2::zero_or_more_args, 1, 2, 3));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-b [{1,2,3} ...]]");
    }
    {
        auto const o = make_option<
            std::vector<int>,
            true,
            false,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", "", po2::one_or_more_args, 1, 2, 3));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-b {1,2,3} ...]");
    }
    {
        auto const o = make_option<
            std::vector<int>,
            true,
            false,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", "", po2::zero_or_more_args, 1, 2, 3));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-b [{1,2,3} ...]]");
    }

    // with a display name
    {
        auto const o = make_option<
            std::vector<int>,
            true,
            false,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", "").with_arg_display_string("blerg"));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-b blerg]");
    }
    {
        auto const o = make_option<
            std::vector<int>,
            true,
            false,
            false,
            std::array<char const *, 2>{c_str, dash_config_str}>(
            po2::response_file("-c,--config", "")
                .with_arg_display_string("Config-File"));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-c Config-File]");
    }

    // special case: remainder
    {
        auto const o = make_option<
            std::vector<std::string_view>,
            true,
            false,
            false,
            std::array<char const *, 1>{blah_str}>(po2::remainder("blah", ""));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [BLAH ...]");
    }

    // special case: remainder with a display name
    {
        auto const o = make_option<
            std::vector<std::string_view>,
            true,
            false,
            false,
            std::array<char const *, 1>{blah_str}>(
            po2::remainder("blah", "")
                .with_arg_display_string("Remaining-Args"));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [Remaining-Args ...]");
    }
}

TEST(printing, print_required_option)
{
    po2::configuration const config;

    // no defaults
    {
        auto const o = make_option<
            std::vector<int>,
            false,
            false,
            false,
            std::array<char const *, 1>{blah_str}>(po2::opt("blah", ""));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " BLAH");
    }
    {
        auto const o = make_option<
            std::vector<int>,
            false,
            false,
            false,
            std::array<char const *, 1>{blah_str}>(
            po2::opt("blah", "", po2::args(2)));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " BLAH BLAH");
    }
    {
        auto const o = make_option<
            std::vector<int>,
            false,
            false,
            false,
            std::array<char const *, 1>{blah_str}>(
            po2::opt("blah", "", po2::one_or_more_args));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " BLAH ...");
    }

    // printable choices
    {
        auto const o = make_option<
            int,
            false,
            false,
            false,
            std::array<char const *, 1>{blah_str}>(
            po2::opt("blah", "", po2::args(1), 1, 2, 3));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " {1,2,3}");
    }
    {
        auto const o = make_option<
            std::vector<int>,
            false,
            false,
            false,
            std::array<char const *, 1>{blah_str}>(
            po2::opt("blah", "", po2::args(2), 1, 2, 3));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " {1,2,3} {1,2,3}");
    }
    {
        auto const o = make_option<
            std::vector<int>,
            false,
            false,
            false,
            std::array<char const *, 1>{blah_str}>(
            po2::opt("blah", "", po2::one_or_more_args, 1, 2, 3));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " {1,2,3} ...");
    }

    // with a display name
    {
        auto const o = make_option<
            int,
            false,
            false,
            false,
            std::array<char const *, 1>{blah_str}>(
            po2::opt("blah", "").with_arg_display_string("blerg"));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " blerg");
    }
}

TEST(printing, print_option_other)
{
    po2::configuration const config;

    {
        auto const o = make_option<
            bool,
            true,
            false,
            false,
            std::array<char const *, 1>{dash_foo_str}>(po2::flag("--foo", ""));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [--foo]");
    }
    {
        auto const o = make_option<
            bool,
            true,
            false,
            true,
            std::array<char const *, 2>{dash_foo_str, f_str}>(
            po2::counted_flag("--foo,-f", ""));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-f[f...]]");
    }
    {
        auto const o = make_option<
            std::string_view,
            true,
            false,
            false,
            std::array<char const *, 2>{version_str, v_str}>(po2::version());
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-v]");
    }
    {
        auto const o = make_option<
            std::string_view,
            true,
            false,
            false,
            std::array<char const *, 1>{h_str}>(po2::help("-h"));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-h]");
    }
    {
        auto const o = make_option<
            std::string_view,
            true,
            false,
            false,
            std::array<char const *, 2>{a_str, ayuda_str}>(
            po2::help("-a,--ayuda", ""));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-a]");
    }
    {
        auto get_help_str = [](po2::configuration const &,
                               po2::commands_seen_vec const &) {
            return std::string("Help message goes here.", "");
        };
        auto const o = make_option<
            std::string_view,
            true,
            false,
            false,
            std::array<char const *, 2>{help_str, h_str}>(
            po2::help().with_help_string(get_help_str));
        auto const [result, _] = po2::v2_dtl::print_option(
            config, o, 8, 8, po2::v2_dtl::max_col_width);
        EXPECT_EQ(result, " [-h]");
    }
}

struct sample
{
    static constexpr bool _v2_dtl_help_specified = false;
} s;

TEST(printing, detail_print_help_synopsis)
{
    std::string const exe = std::string("foo") + po2::v2_dtl::fs_sep + "bar";

    po2::commands_seen_vec no_commands_seen;

    {
        constexpr auto options = std::tuple(
            make_option<
                int,
                false,
                false,
                false,
                std::array<char const *, 1>{foo_str}>(po2::opt("foo", "")));
        constexpr std::tuple<> no_commands;
        auto const result = po2::v2_dtl::print_help_synopsis<sample>(
            options,
            no_commands,
            po2::configuration{},
            sv(exe),
            sv("A program that does things."),
            no_commands_seen);
        EXPECT_EQ(result, R"(usage:  foo/bar [-h] FOO

A program that does things.
)");
    }

    {
        constexpr auto options =
            std::tuple(make_option<
                       std::optional<int>,
                       false,
                       false,
                       false,
                       std::array<char const *, 1>{dash_foo_str}>(
                po2::opt("--foo", "")));
        constexpr std::tuple<> no_commands;
        auto const result = po2::v2_dtl::print_help_synopsis<sample>(
            options,
            no_commands,
            po2::configuration{},
            sv(exe),
            sv("A program that does things."),
            no_commands_seen);
        EXPECT_EQ(result, R"(usage:  foo/bar [-h] --foo FOO

A program that does things.
)");
    }

    {
        constexpr auto options =
            std::tuple(make_option<
                       std::vector<int>,
                       false,
                       false,
                       false,
                       std::array<char const *, 1>{foo_str}>(
                po2::opt("foo", "", po2::args(30))));
        constexpr std::tuple<> no_commands;
        auto const result = po2::v2_dtl::print_help_synopsis<sample>(
            options,
            no_commands,
            po2::configuration{},
            sv(exe),
            sv("A program that does things."),
            no_commands_seen);
        EXPECT_EQ(result, R"(usage:  foo/bar [-h]
                FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO

A program that does things.
)");
    }

    {
        std::string const long_exe = std::string("foo") + po2::v2_dtl::fs_sep +
                                     "barrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrr";
        constexpr auto options =
            std::tuple(make_option<
                       std::vector<int>,
                       false,
                       false,
                       false,
                       std::array<char const *, 1>{foo_str}>(
                po2::opt("foo", "", po2::args(30))));
        constexpr std::tuple<> no_commands;
        auto const result = po2::v2_dtl::print_help_synopsis<sample>(
            options,
            no_commands,
            po2::configuration{},
            sv(long_exe),
            sv("A program that does things."),
            no_commands_seen);
        EXPECT_EQ(result, R"(usage:  foo/barrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrr [-h]
        FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO

A program that does things.
)");
    }
}

struct sample_w_help
{
    static constexpr bool _v2_dtl_help_specified = true;
};

TEST(printing, detail_print_help_post_synopsis)
{
    std::string const exe = std::string("foo") + po2::v2_dtl::fs_sep + "bar";

    po2::commands_seen_vec no_commands_seen;

    {
        constexpr auto options =
            std::tuple(make_option<
                       int,
                       false,
                       false,
                       false,
                       std::array<char const *, 1>{foo_str}>(
                po2::opt("foo", "a positional arg")));
        constexpr std::tuple<> no_commands;
        constexpr std::array<po2::v2_dtl::group, 0> no_groups;
        auto const result =
            po2::v2_dtl::print_help_post_synopsis<sample_w_help>(
                options,
                no_commands,
                po2::configuration{},
                sv(exe),
                no_commands_seen,
                no_groups);
        EXPECT_EQ(result, R"(
positional arguments:
  foo  a positional arg

response files:
  Use '@file' to load a file containing command line arguments.
)");
    }
    {
        constexpr auto options =
            std::tuple(make_option<
                       int,
                       false,
                       false,
                       false,
                       std::array<char const *, 1>{foo_str}>(
                po2::opt("foo", "a positional arg")));
        constexpr std::tuple<> no_commands;
        constexpr std::array<po2::v2_dtl::group, 0> no_groups;
        auto const result = po2::v2_dtl::print_help_post_synopsis<sample>(
            options,
            no_commands,
            po2::configuration{},
            sv(exe),
            no_commands_seen,
            no_groups);
        EXPECT_EQ(result, R"(
positional arguments:
  foo         a positional arg

optional arguments:
  -h, --help  Print this help message and exit

response files:
  Use '@file' to load a file containing command line arguments.
)");
    }
    {
        constexpr auto options =
            std::tuple(make_option<
                       int,
                       true,
                       false,
                       false,
                       std::array<char const *, 1>{dash_foo_str}>(
                po2::opt("--foo", "an optional arg", po2::args(1))));
        constexpr std::tuple<> no_commands;
        constexpr std::array<po2::v2_dtl::group, 0> no_groups;
        auto const result =
            po2::v2_dtl::print_help_post_synopsis<sample_w_help>(
                options,
                no_commands,
                po2::configuration{},
                sv(exe),
                no_commands_seen,
                no_groups);
        EXPECT_EQ(result, R"(
optional arguments:
  --foo  an optional arg

response files:
  Use '@file' to load a file containing command line arguments.
)");
    }
    {
        constexpr auto options = std::tuple(
            make_option<
                int,
                true,
                false,
                false,
                std::array<char const *, 1>{dash_foo_str}>(
                po2::opt("--foo", "an optional arg", po2::args(1))),
            make_option<
                int,
                true,
                false,
                false,
                std::array<char const *, 1>{dash_bar_str}>(
                po2::opt("--bar", "another optional arg", po2::args(1))),
            make_option<
                int,
                true,
                false,
                false,
                std::array<char const *, 1>{dash_baz_str}>(po2::opt(
                "--baz",
                "a third optional arg, with a really, really long description "
                "that is almost certain to require line-wrapping",
                po2::args(1))));
        constexpr std::tuple<> no_commands;
        constexpr std::array<po2::v2_dtl::group, 0> no_groups;
        auto const result = po2::v2_dtl::print_help_post_synopsis<sample>(
            options,
            no_commands,
            po2::configuration{},
            sv(exe),
            no_commands_seen,
            no_groups);
        EXPECT_EQ(result, R"(
optional arguments:
  -h, --help  Print this help message and exit
  --foo       an optional arg
  --bar       another optional arg
  --baz       a third optional arg, with a really, really long description that 
              is almost certain to require line-wrapping

response files:
  Use '@file' to load a file containing command line arguments.
)");
    }
}

struct[[= po2::command("cmd1", "the first command")]] simple_is_command_1
{
    // clang-format off
    [[= po2::opt("a foo1 option")]]
    int foo1 = 42;

    [[= po2::opt("a bar1 option")]]
    std::optional<int> bar1 = 13;
    // clang-format on
};

struct[[= po2::command("cmd2", "the second command")]] simple_is_command_2
{
    // clang-format off
    [[= po2::group("group1")]]
    [[= po2::opt("a foo2 option")]]
    int foo2 = 42;

    [[= po2::opt("a bar2 option")]]
    std::optional<int> bar2 = 13;
    // clang-format on
};

struct[[= po2::cli]] simple_has_commands
{
    // clang-format off
    [[= po2::opt("a foo option")]]
    int foo = 42;

    [[= po2::mutually_exclusive_with("baz", "quux1", "quux2")]]
    [[= po2::opt("a bar option")]]
    std::optional<int> bar = 13;

    [[= po2::opt("a baz option")]]
    std::optional<int> baz;

    [[= po2::opt("a quux1 option")]]
    std::optional<int> quux1;

    [[= po2::opt("a quux2 option")]]
    std::optional<int> quux2;
    // clang-format on

    std::variant<simple_is_command_1, simple_is_command_2> command;
};

struct[[= po2::cli]] simple_has_commands_w_help
{
    // clang-format off
    [[= po2::opt("a foo option")]]
    int foo = 42;

    [[= po2::mutually_exclusive_with("baz", "quux1", "quux2")]]
    [[= po2::opt("a bar option")]]
    std::optional<int> bar = 13;

    [[= po2::opt("a baz option")]]
    std::optional<int> baz;

    [[= po2::opt("a quux1 option")]]
    std::optional<int> quux1;

    [[= po2::opt("a quux2 option")]]
    std::optional<int> quux2;

    [[= po2::help("-h")]]
    int h = 42;
    // clang-format on

    std::variant<simple_is_command_1, simple_is_command_2> command;
};

TEST(printing, detail_print_help_synopsis_commands)
{
    std::string const exe = std::string("foo") + po2::v2_dtl::fs_sep + "bar";

    {
        po2::commands_seen_vec commands_seen;
        auto const result =
            po2::v2_dtl::print_help_synopsis<simple_has_commands>(
                simple_has_commands::_v2_dtl_get_options(),
                simple_has_commands::_v2_dtl_get_commands(),
                po2::configuration{},
                sv(exe),
                sv("A program that does things."),
                commands_seen);
        EXPECT_EQ(
            result,
            R"(usage:  foo/bar [-h] FOO [--bar BAR] [--baz BAZ] [--quux1 QUUX1] [--quux2 QUUX2]
                COMMAND

A program that does things.
)");
    }

    {
        po2::commands_seen_vec commands_seen;
        commands_seen.push_back("cmd2");
        auto const result =
            po2::v2_dtl::print_help_synopsis<simple_has_commands>(
                simple_has_commands::_v2_dtl_get_options(),
                simple_has_commands::_v2_dtl_get_commands(),
                po2::configuration{},
                sv(exe),
                sv("A program that does things."),
                commands_seen);
        EXPECT_EQ(
            result,
            R"(usage:  foo/bar cmd2 [-h] FOO [--bar BAR] [--baz BAZ] [--quux1 QUUX1]
                     [--quux2 QUUX2] FOO2 [--bar2 BAR2]

A program that does things.
)");
    }

    {
        po2::commands_seen_vec commands_seen;
        auto const result =
            po2::v2_dtl::print_help_post_synopsis<simple_has_commands>(
                simple_has_commands::_v2_dtl_get_options(),
                simple_has_commands::_v2_dtl_get_commands(),
                po2::configuration{},
                sv(exe),
                commands_seen,
                simple_has_commands::_v2_dtl_groups);
        EXPECT_EQ(result, R"(
commands:
  cmd1        the first command
  cmd2        the second command

positional arguments:
  FOO         a foo option

optional arguments:
  -h, --help  Print this help message and exit
  --bar       a bar option (default: 13) (may not be used with '--baz', '--
              quux1' or '--quux2')
  --baz       a baz option (may not be used with '--bar', '--quux1' or '--
              quux2')
  --quux1     a quux1 option (may not be used with '--bar', '--baz' or '--
              quux2')
  --quux2     a quux2 option (may not be used with '--bar', '--baz' or '--
              quux1')

response files:
  Use '@file' to load a file containing command line arguments.

Use 'foo/bar CMD -h' for help on command CMD.
)");
    }

    {
        po2::commands_seen_vec commands_seen;
        auto const result =
            po2::v2_dtl::print_help_post_synopsis<simple_has_commands_w_help>(
                simple_has_commands_w_help::_v2_dtl_get_options(),
                simple_has_commands_w_help::_v2_dtl_get_commands(),
                po2::configuration{},
                sv(exe),
                commands_seen,
                simple_has_commands_w_help::_v2_dtl_groups);
        EXPECT_EQ(result, R"(
commands:
  cmd1     the first command
  cmd2     the second command

positional arguments:
  FOO      a foo option

optional arguments:
  -h       Print this help message and exit
  --bar    a bar option (default: 13) (may not be used with '--baz', '--quux1' 
           or '--quux2')
  --baz    a baz option (may not be used with '--bar', '--quux1' or '--quux2')
  --quux1  a quux1 option (may not be used with '--bar', '--baz' or '--quux2')
  --quux2  a quux2 option (may not be used with '--bar', '--baz' or '--quux1')

response files:
  Use '@file' to load a file containing command line arguments.

Use 'foo/bar CMD -h' for help on command CMD.
)");
    }

    {
        po2::commands_seen_vec commands_seen;
        commands_seen.push_back("cmd2");
        auto const result =
            po2::v2_dtl::print_help_post_synopsis<simple_has_commands_w_help>(
                simple_has_commands_w_help::_v2_dtl_get_options(),
                simple_has_commands_w_help::_v2_dtl_get_commands(),
                po2::configuration{.response_file_note = ""},
                sv(exe),
                commands_seen,
                simple_has_commands_w_help::_v2_dtl_groups);
        EXPECT_EQ(result, R"(
positional arguments:
  FOO      a foo option

optional arguments:
  -h       Print this help message and exit
  --bar    a bar option (default: 13) (may not be used with '--baz', '--quux1' 
           or '--quux2')
  --baz    a baz option (may not be used with '--bar', '--quux1' or '--quux2')
  --quux1  a quux1 option (may not be used with '--bar', '--baz' or '--quux2')
  --quux2  a quux2 option (may not be used with '--bar', '--baz' or '--quux1')

group1:
  FOO2     a foo2 option
  --bar2   a bar2 option (default: 13)
)");
    }
}
#endif

struct[[= po2::cli]] many_args
{
    // clang-format off

    [[= po2::group("foo")]]

    [[= po2::opt("--iters", "number of iterations")]]
    std::optional<int> iterations = 1;

    [[= po2::opt("width of each iteration")]]
    std::optional<int> width;

    [[= po2::close_group()]]

    [[= po2::mutually_exclusive_with("other_height")]]
    [[= po2::opt("height of each iteration")]]
    std::optional<short> height;

    [[= po2::opt("other height of each iteration", po2::args(1), 1, 2, 4, 8)]]
    std::optional<short> other_height;

    [[= po2::group("bar")]]

    [[= po2::opt("--file-name", "file to use")]]
    std::filesystem::path file;

    // Maybe also allow std::string{_view}?
    [[= po2::remainder("remaining_args", "unhandled arguments at the end of the command line")]]
    std::vector<std::string> remainder;

    [[= po2::flag("--dont-use-compression,-d", "don't use compression")]]
    bool use_compression = true;

    [[= po2::counted_flag("v", "verbose output; repeat for more verbosity")]]
    int verbosity = 0;

    [[= po2::version()]]
    std::string version = "1.2.4";

    [[= po2::response_file("--config")]]
    std::filesystem::path config_file;

    // clang-format on
};

TEST(printing, help_from_parse_command_line)
{
    std::vector<std::string> cl_args({"/usr/bin/executable", "-h"});
    std::ostringstream out;
    std::ostringstream err;
    try {
        many_args const args = boost::program_options_2::parse_command_line(
            cl_args, "A program.", out, err);
    } catch (int code) {
        EXPECT_EQ(
            out.str(),
            R"(usage:  executable [-h] [--iters ITERS] [--width WIDTH] [--height HEIGHT]
                   [--other-height {1,2,4,8}] --file-name FILE-NAME [-d]
                   [--v[v...]] [-v] [--config CONFIG] [REMAINING_ARGS ...]

A program.

optional arguments:
  -h, --help            Print this help message and exit
  --height              height of each iteration (may not be used with '--other-
                        height')
  --other-height        other height of each iteration (may not be used with '--
                        height')

foo:
  --iters               number of iterations (default: 1)
  --width               width of each iteration

bar:
  --file-name           file to use
  --remaining_args      unhandled arguments at the end of the command line
  --dont-use-compression, -d
                        don't use compression
  --v                   verbose output; repeat for more verbosity
  --version, -v         Print the version and exit
  --config              Load the given response file, and parse the options it 
                        contains; '@file' works as well
)");
        EXPECT_TRUE(err.str().empty());
        EXPECT_EQ(code, 0);
    }
}
