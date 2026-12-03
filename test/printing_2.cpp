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
        auto const v = po2::detail::names_view("");
        EXPECT_EQ(std::ranges::distance(v), 0);
    }
    {
        auto const v = po2::detail::names_view("blah");
        EXPECT_EQ(std::ranges::distance(v), 1);
        EXPECT_EQ(std::string_view(*v.begin()), "blah");
    }
    {
        auto const v = po2::detail::names_view("-b,--blah");
        EXPECT_EQ(std::ranges::distance(v), 2);
        EXPECT_EQ(std::string_view(*v.begin()), "-b");
        EXPECT_EQ(std::string_view(*std::next(v.begin())), "--blah");
    }
    {
        auto const v = po2::detail::names_view(",--blah");
        EXPECT_EQ(std::ranges::distance(v), 2);
        EXPECT_EQ(std::string_view(*v.begin()), "");
        EXPECT_EQ(std::string_view(*std::next(v.begin())), "--blah");
    }
    {
        auto const v = po2::detail::names_view("-b,,--blah");
        EXPECT_EQ(std::ranges::distance(v), 3);
        EXPECT_EQ(std::string_view(*v.begin()), "-b");
        EXPECT_EQ(std::string_view(*std::next(v.begin(), 1)), "");
        EXPECT_EQ(std::string_view(*std::next(v.begin(), 2)), "--blah");
    }
    {
        auto const v = po2::detail::names_view("--blah,");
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
    typename Option>
constexpr auto make_option(Option const & option)
{
    return po2::v2_dtl::option_wrapper<
        Option,
        MemberType,
        0,
        Optional,
        HasDefault,
        Repeatable,
        Names,
        std::array<int, 0>{}>{option, "", -1};
}

constexpr char const * blah_str = "blah";
constexpr char const * foo_str = "foo";
constexpr char const * dash_blah_str = "--blah";
constexpr char const * b_str = "-b";
constexpr char const * dash_foo_str = "--foo";
constexpr char const * f_str = "-f";
constexpr char const * version_str = "--version";
constexpr char const * v_str = "-v";
constexpr char const * help_str = "--help";
constexpr char const * h_str = "-h";
constexpr char const * ayuda_str = "--ayuda";
constexpr char const * a_str = "-a";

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
                po2::opt("foo", "", po2::args(2)).with_display_name("bar")),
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
                    .with_display_name("bar")),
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
    po2::customizable_strings const strings;

    // no defaults
    {
        auto const o = make_option<
            int,
            true,
            false,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", ""));
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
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
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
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
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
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
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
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
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [-b B ...]");
    }

#if 0 // Now ill-formed
    // unprintable choice type
    {
        auto const o = make_option<my_int, true, false>(po2::opt(
            "-b,--blah", "", po2::args(1), my_int{1}, my_int{2}, my_int{3}));
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [-b B]");
    }
#endif
    // printable choices
    {
        auto const o = make_option<
            int,
            true,
            false,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", "", po2::args(1), 1, 2, 3));
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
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
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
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
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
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
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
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
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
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
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [-b [{1,2,3} ...]]");
    }

    // with defaults
    {
        auto const o = make_option<
            int,
            true,
            true,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", ""));
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [-b B]");
    }
#if 0 // TODO: Now moot?
    {
        auto const arg = po2::with_default(
            po2::argument<std::optional<int>>(
                "-b,--blah", "", po2::zero_or_one),
            42);
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [-b [B]]");
    }
    {
        auto const arg = po2::with_default(
            po2::argument<std::vector<int>>("-b,--blah", "", 2),
            std::vector<int>({42}));
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [-b B B]");
    }
    {
        auto const arg = po2::with_default(
            po2::argument<std::vector<int>>("-b,--blah", "", 2), 42);
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [-b B B]");
    }
    {
        auto const arg = po2::with_default(
            po2::argument<int>("-b,--blah", "", 1, 1, 2, 3), 3);
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [-b {1,2,3}]");
    }
#endif

    // add a display name
    {
        auto const o = make_option<
            std::vector<int>,
            true,
            false,
            false,
            std::array<char const *, 2>{b_str, dash_blah_str}>(
            po2::opt("-b,--blah", "").with_display_name("blerg"));
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [-b blerg]");
    }

    // special case: positional
    {
        auto const o = make_option<
            std::vector<std::string_view>,
            true,
            false,
            false,
            std::array<char const *, 1>{blah_str}>(po2::remainder("blah", ""));
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [BLAH ...]");
    }
}

TEST(printing, print_required_option)
{
    po2::customizable_strings const strings;

    // no defaults
    {
        auto const o = make_option<
            std::vector<int>,
            false,
            false,
            false,
            std::array<char const *, 1>{blah_str}>(po2::opt("blah", ""));
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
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
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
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
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " BLAH ...");
    }

#if 0 // Now ill-formed
    // unprintable choice type
    {
        auto const arg = po2::positional<my_int>(
            "blah", "", 1, my_int{1}, my_int{2}, my_int{3});
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " BLAH");
    }
#endif
    // printable choices
    {
        auto const o = make_option<
            int,
            false,
            false,
            false,
            std::array<char const *, 1>{blah_str}>(
            po2::opt("blah", "", po2::args(1), 1, 2, 3));
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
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
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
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
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " {1,2,3} ...");
    }

    // add a display name
    {
        auto const o = make_option<
            int,
            false,
            false,
            false,
            std::array<char const *, 1>{blah_str}>(
            po2::opt("blah", "").with_display_name("blerg"));
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " blerg");
    }
}

TEST(printing, print_option_other)
{
    po2::customizable_strings const strings;

    {
        auto const o = make_option<
            bool,
            true,
            false,
            false,
            std::array<char const *, 1>{dash_foo_str}>(po2::flag("--foo", ""));
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [--foo]");
    }
#if 0 // Now moot
    {
        auto const arg = po2::inverted_flag("--foo", "");
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [--foo]");
    }
#endif
    {
        auto const o = make_option<
            bool,
            true,
            false,
            true,
            std::array<char const *, 2>{dash_foo_str, f_str}>(
            po2::counted_flag("--foo,-f", ""));
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [-f[f...]]");
    }
    {
        auto const o = make_option<
            std::string_view,
            true,
            false,
            false,
            std::array<char const *, 2>{version_str, v_str}>(po2::version());
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [-v]");
    }
    {
        auto const o = make_option<
            std::string_view,
            true,
            false,
            false,
            std::array<char const *, 1>{h_str}>(po2::help("-h"));
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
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
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [-a]");
    }
    {
        auto get_help_str = [](po2::customizable_strings const &) {
            return std::string("Help message goes here.", "");
        };
        auto const o = make_option<
            std::string_view,
            true,
            false,
            false,
            std::array<char const *, 2>{help_str, h_str}>(
            po2::help().with_help_string(get_help_str));
        auto const [result, _] = po2::v2_dtl::print_option(strings, o, 8, 8);
        EXPECT_EQ(result, " [-h]");
    }
}

TEST(printing, detail_print_help_synopsis)
{
    std::string const exe = std::string("foo") + po2::detail::fs_sep + "bar";

    {
        constexpr auto options = std::tuple(
            make_option<
                int,
                false,
                false,
                false,
                std::array<char const *, 1>{foo_str}>(po2::opt("foo", "")));
        auto const result = po2::v2_dtl::print_help_synopsis(
            options,
            po2::customizable_strings{},
            sv(exe),
            sv("A program that does things."),
            true);
        EXPECT_EQ(result, R"(usage:  foo/bar FOO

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
        auto const result = po2::v2_dtl::print_help_synopsis(
            options,
            po2::customizable_strings{},
            sv(exe),
            sv("A program that does things."),
            true);
        EXPECT_EQ(result, R"(usage:  foo/bar
                FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO

A program that does things.
)");
    }

    {
        std::string const long_exe = std::string("foo") + po2::detail::fs_sep +
                                     "barrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrr";
        constexpr auto options =
            std::tuple(make_option<
                       std::vector<int>,
                       false,
                       false,
                       false,
                       std::array<char const *, 1>{foo_str}>(
                po2::opt("foo", "", po2::args(30))));
        auto const result = po2::v2_dtl::print_help_synopsis(
            options,
            po2::customizable_strings{},
            sv(long_exe),
            sv("A program that does things."),
            true);
        EXPECT_EQ(
            result, R"(usage:  foo/barrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrr
        FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO FOO

A program that does things.
)");
    }
}

po2::customizable_strings user_strings()
{
    po2::customizable_strings retval;
    retval.usage_text = "USAGE: ";
    retval.positional_section_text = "POSITIONAL arguments:";
    retval.optional_section_text = "OPTIONAL arguments:";
    retval.default_help_names = "-r,--redacted";
    retval.help_description = "Nothing to see here.";
    return retval;
}

struct[[= po2::cli]] simple
{
    [[= po2::opt("a foo option")]]
    int foo = 42;
};

TEST(printing, parse_command_line_help)
{
    {
        [[maybe_unused]] simple s = po2::parse_command_line(
            std::vector<std::string>({"prog", "--foo", "13"}), "", std::cout);
    }

#if 0
    std::string strings = std::string("foo") + po2::detail::fs_sep + "bar";
    strings += '\0';
    strings += "-h";
    strings += '\0';

    int const argc = 2;
    char const * argv[2] = {
        strings.c_str(), strings.c_str() + strings.size() - 3};

    {
        std::ostringstream os;
        try {
            po2::parse_command_line(
                argc,
                argv,
                "A test program to see how things work.",
                os,
                po2::argument("--non-positional", "A non-positional argument."),
                po2::positional("positional", "A positional argument."),
                po2::positional(
                    "a-very-very-very-obnoxiously-long-positional",
                    "Another positional argument."),
                po2::argument(
                    "--non-pos-2", "A second non-positional argument."));
        } catch (int) {
        }
        EXPECT_EQ(
            os.str(),
            R"(usage:  bar [-h] [--non-positional NON-POSITIONAL] POSITIONAL
            A-VERY-VERY-VERY-OBNOXIOUSLY-LONG-POSITIONAL [--non-pos-2 NON-POS-2]

A test program to see how things work.

positional arguments:
  positional            A positional argument.
  a-very-very-very-obnoxiously-long-positional
                        Another positional argument.

optional arguments:
  -h, --help            Print this help message and exit
  --non-positional      A non-positional argument.
  --non-pos-2           A second non-positional argument.

response files:
  Use '@file' to load a file containing command line arguments.
)");
    }

    {
        std::ostringstream os;
        try {
            po2::parse_command_line(
                argc,
                argv,
                "A test program to see how things work.",
                os,
                po2::argument("--non-positional", "A non-positional argument."),
                po2::positional("positional", "A positional argument."),
                po2::argument(
                    "--an,--arg,--with,--many-names,--only,-a,--single,--short,"
                    "--one",
                    "Another non-positional argument."),
                po2::argument(
                    "--non-pos-2",
                    "A second non-positional argument.  This one has a "
                    "particularly long description, just so we can see what "
                    "the "
                    "column-wrapping looks like."));
        } catch (int) {
        }
        EXPECT_EQ(
            os.str(),
            R"(usage:  bar [-h] [--non-positional NON-POSITIONAL] POSITIONAL [-a A]
            [--non-pos-2 NON-POS-2]

A test program to see how things work.

positional arguments:
  positional            A positional argument.

optional arguments:
  -h, --help            Print this help message and exit
  --non-positional      A non-positional argument.
  --an, --arg, --with, --many-names, --only, -a, --single, --short, --one
                        Another non-positional argument.
  --non-pos-2           A second non-positional argument.  This one has a 
                        particularly long description, just so we can see what 
                        the column-wrapping looks like.

response files:
  Use '@file' to load a file containing command line arguments.
)");
    }

    {
        std::string strings = std::string("foo") + po2::detail::fs_sep + "bar";
        strings += '\0';
        strings += "-r";
        strings += '\0';

        int const argc = 2;
        char const * argv[2] = {
            strings.c_str(), strings.c_str() + strings.size() - 3};

        std::ostringstream os;
        try {
            po2::parse_command_line(
                argc,
                argv,
                "A test program to see how things work.",
                os,
                user_strings(),
                po2::argument("--non-positional", "A non-positional argument."),
                po2::positional("positional", "A positional argument."),
                po2::argument(
                    "--an,--arg,--with,--many-names,--only,-a,--single,--short,"
                    "--one",
                    "Another non-positional argument."),
                po2::argument(
                    "--non-pos-2",
                    "A second non-positional argument.  This one has a "
                    "particularly long description, just so we can see what "
                    "the "
                    "column-wrapping looks like."));
        } catch (int) {
        }
        EXPECT_EQ(
            os.str(),
            R"(USAGE:  bar [-r] [--non-positional NON-POSITIONAL] POSITIONAL [-a A]
            [--non-pos-2 NON-POS-2]

A test program to see how things work.

POSITIONAL arguments:
  positional            A positional argument.

OPTIONAL arguments:
  -r, --redacted        Nothing to see here.
  --non-positional      A non-positional argument.
  --an, --arg, --with, --many-names, --only, -a, --single, --short, --one
                        Another non-positional argument.
  --non-pos-2           A second non-positional argument.  This one has a 
                        particularly long description, just so we can see what 
                        the column-wrapping looks like.

response files:
  Use '@file' to load a file containing command line arguments.
)");
    }
}

TEST(printing, response_file)
{
    {
        std::ostringstream os;
        try {
            std::vector<std::string_view> args = {"prog"};
            po2::parse_command_line(
                args,
                "A program.",
                os,
                po2::response_file("--config"),
                po2::positional("positional", "A positional argument."));
        } catch (int) {
        }
        EXPECT_EQ(
            os.str(),
            R"(error: one or more missing positional arguments, starting with 'POSITIONAL'

usage:  prog [-h] [--config CONFIG] POSITIONAL

A program.

positional arguments:
  positional  A positional argument.

optional arguments:
  -h, --help  Print this help message and exit
  --config    Load the given response file, and parse the options it contains; 
              '@file' works as well
)");
    }
    {
        std::ostringstream os;
        try {
            std::vector<std::string_view> args = {"prog"};
            po2::parse_command_line(
                args,
                "A program.",
                os,
                po2::positional("positional", "A positional argument."));
        } catch (int) {
        }
        EXPECT_EQ(
            os.str(),
            R"(error: one or more missing positional arguments, starting with 'POSITIONAL'

usage:  prog [-h] POSITIONAL

A program.

positional arguments:
  positional  A positional argument.

optional arguments:
  -h, --help  Print this help message and exit

response files:
  Use '@file' to load a file containing command line arguments.
)");
    }
    {
        po2::customizable_strings strings;
        strings.response_file_note = "";

        std::ostringstream os;
        try {
            std::vector<std::string_view> args = {"prog"};
            po2::parse_command_line(
                args,
                "A program.",
                os,
                strings,
                po2::positional("positional", "A positional argument."));
        } catch (int) {
        }
        EXPECT_EQ(
            os.str(),
            R"(error: one or more missing positional arguments, starting with 'POSITIONAL'

usage:  prog [-h] POSITIONAL

A program.

positional arguments:
  positional  A positional argument.

optional arguments:
  -h, --help  Print this help message and exit
)");
    }
#endif
}
