// Copyright (C) 2026 T. Zachary Laine
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
#define BOOST_PROGRAM_OPTIONS_2_TESTING
#include <boost/program_options_2/parse_command_line_2.hpp>

#include "ill_formed.hpp"

#include <gtest/gtest.h>


namespace po2 = boost::program_options_2;

// TODO: Operations needed/to be tested: 1) parse from command line only; 2)
// print help message; 3) save response file (text and json); and 4) parse
// from response file + command line (command line duplicates win).

namespace ns_1 {
    struct[[= po2::cli]] custom_help
    {
        // clang-format off
        [[= po2::opt("-i,--iters", "number of iterations")]]
        std::optional<int> iterations = 1;
        // clang-format on
    };

    po2::configuration const config{
        .help_names = "-j,--jelp",
        .help_description = "Print this jelp message"};
}

TEST(parse_command_line_2, custom_help_1_)
{
    {
        std::vector<std::string> cl_args({"executable", "-j", "--iters", "4"});
        std::ostringstream out;
        std::ostringstream err;
        try {
            [[maybe_unused]] ns_1::custom_help const s =
                boost::program_options_2::parse_command_line(
                    cl_args, "A program.", out, err);
        } catch (int code) {
            EXPECT_EQ(out.str(), R"(usage:  executable [-j] [-i I]

A program.

optional arguments:
  -j, --jelp   Print this jelp message
  -i, --iters  number of iterations (default: 1)

response files:
  Use '@file' to load a file containing command line arguments.
)");
            EXPECT_TRUE(err.str().empty());
            EXPECT_EQ(code, 0);
        }
    }
    {
        std::vector<std::string> cl_args({"executable", "--kelp", "-i", "9"});
        std::ostringstream out;
        std::ostringstream err;
        po2::configuration const config{
            .help_names = "-k,--kelp",
            .help_description = "Print this kelp message"};
        try {
            [[maybe_unused]] ns_1::custom_help const s =
                boost::program_options_2::parse_command_line(
                    cl_args, "A program.", out, err, config);
        } catch (int code) {
            EXPECT_EQ(out.str(), R"(usage:  executable [-k] [-i I]

A program.

optional arguments:
  -k, --kelp   Print this kelp message
  -i, --iters  number of iterations (default: 1)

response files:
  Use '@file' to load a file containing command line arguments.
)");
            EXPECT_TRUE(err.str().empty());
            EXPECT_EQ(code, 0);
        }
    }
}

std::string
custom_help_string(po2::configuration const &, po2::commands_seen_vec const &)
{
    return "This is custom help text.";
}

struct[[= po2::cli.with_help_func(custom_help_string)]] custom_help_2
{
    // clang-format off
    [[= po2::opt("-i,--iters", "number of iterations")]]
    std::optional<int> iterations = 1;
    // clang-format on
};

TEST(parse_command_line_2, custom_help_2_)
{
    {
        std::vector<std::string> cl_args({"executable", "-j"});
        std::ostringstream out;
        std::ostringstream err;
        po2::configuration const config{
            .help_names = "-j,--jelp",
            .help_description = "Print this jelp message"};
        try {
            [[maybe_unused]] custom_help_2 const s =
                boost::program_options_2::parse_command_line(
                    cl_args, "A program.", out, err, config);
        } catch (int code) {
            EXPECT_EQ(out.str(), R"(This is custom help text.)");
            EXPECT_TRUE(err.str().empty());
            EXPECT_EQ(code, 0);
        }
    }
}

struct[[= po2::cli]] one_option_1
{
    // clang-format off
    [[= po2::opt("-i,--iters,", "number of iterations")]]
    std::optional<int> iterations = 1;
    // clang-format on
};

TEST(parse_command_line_2, one_option_1_)
{
    {
        std::vector<std::string> cl_args({"executable", "-i", "9"});
        std::ostringstream out;
        std::ostringstream err;
        one_option_1 const s = boost::program_options_2::parse_command_line(
            cl_args, "A program.", out, err);
        EXPECT_TRUE(out.str().empty());
        EXPECT_TRUE(err.str().empty());
        EXPECT_TRUE(s.iterations);
        EXPECT_EQ(*s.iterations, 9);
    }
    {
        std::vector<std::string> cl_args({"executable", "--iters", "4"});
        std::ostringstream out;
        std::ostringstream err;
        one_option_1 const s = boost::program_options_2::parse_command_line(
            cl_args, "A program.", out, err);
        EXPECT_TRUE(out.str().empty());
        EXPECT_TRUE(err.str().empty());
        EXPECT_TRUE(s.iterations);
        EXPECT_EQ(*s.iterations, 4);
    }
    {
        std::vector<std::string> cl_args({"executable", "--iterations", "13"});
        std::ostringstream out;
        std::ostringstream err;
        one_option_1 const s = boost::program_options_2::parse_command_line(
            cl_args, "A program.", out, err);
        EXPECT_TRUE(out.str().empty());
        EXPECT_TRUE(err.str().empty());
        EXPECT_TRUE(s.iterations);
        EXPECT_EQ(*s.iterations, 13);
    }
}

struct my_int
{
    int i = 0;
};
template<class CharT>
struct std::formatter<my_int, CharT> : std::formatter<int, CharT>
{
    template<class Context>
    auto format(my_int const & mi, Context & ctx) const
    {
        return std::formatter<int, CharT>::format(mi.i, ctx);
    }
};
constexpr auto my_int_p = boost::parser::transform(
    [](int i) { return my_int{i}; })[boost::parser::int_];
template<>
constexpr auto po2::custom_argument_parser_for<my_int> = my_int_p;

struct[[= po2::cli]] one_option_2
{
    // clang-format off
    [[= po2::opt("-i,--iters,", "number of iterations")]]
    std::optional<my_int> iterations = my_int{1};
    // clang-format on
};

TEST(parse_command_line_2, one_option_2_)
{
    {
        std::vector<std::string> cl_args({"executable", "-i", "9"});
        std::ostringstream out;
        std::ostringstream err;
        one_option_2 const s = boost::program_options_2::parse_command_line(
            cl_args, "A program.", out, err);
        EXPECT_TRUE(out.str().empty());
        EXPECT_TRUE(err.str().empty());
        EXPECT_TRUE(s.iterations);
        EXPECT_EQ(s.iterations->i, 9);
    }
    {
        std::vector<std::string> cl_args({"executable", "--iters", "4"});
        std::ostringstream out;
        std::ostringstream err;
        one_option_2 const s = boost::program_options_2::parse_command_line(
            cl_args, "A program.", out, err);
        EXPECT_TRUE(out.str().empty());
        EXPECT_TRUE(err.str().empty());
        EXPECT_TRUE(s.iterations);
        EXPECT_EQ(s.iterations->i, 4);
    }
    {
        std::vector<std::string> cl_args({"executable", "--iterations", "13"});
        std::ostringstream out;
        std::ostringstream err;
        one_option_2 const s = boost::program_options_2::parse_command_line(
            cl_args, "A program.", out, err);
        EXPECT_TRUE(out.str().empty());
        EXPECT_TRUE(err.str().empty());
        EXPECT_TRUE(s.iterations);
        EXPECT_EQ(s.iterations->i, 13);
    }
}

struct[[= po2::cli]] one_option_3
{
    // clang-format off
    [[= po2::repeatable_opt("-i,--iters,", "number of iterations")]]
    std::vector<my_int> iterations;
    // clang-format on
};

TEST(parse_command_line_2, one_option_3_)
{
    {
        std::vector<std::string> cl_args({"executable", "-i", "9"});
        std::ostringstream out;
        std::ostringstream err;
        one_option_3 const s = boost::program_options_2::parse_command_line(
            cl_args, "A program.", out, err);
        EXPECT_TRUE(out.str().empty());
        EXPECT_TRUE(err.str().empty());
        EXPECT_EQ(s.iterations.size(), 1u);
        EXPECT_EQ(s.iterations[0].i, 9);
    }
    {
        std::vector<std::string> cl_args({"executable", "-i", "9", "--iters", "13"});
        std::ostringstream out;
        std::ostringstream err;
        one_option_3 const s = boost::program_options_2::parse_command_line(
            cl_args, "A program.", out, err);
        EXPECT_TRUE(out.str().empty());
        EXPECT_TRUE(err.str().empty());
        EXPECT_EQ(s.iterations.size(), 2u);
        EXPECT_EQ(s.iterations[0].i, 9);
        EXPECT_EQ(s.iterations[1].i, 13);
    }
}

struct[[= po2::cli]] one_option_4
{
    // clang-format off
    [[= po2::repeatable_opt("-i,--iters,", "number of iterations")]]
    boost::container::static_vector<my_int, 16> iterations;
    // clang-format on
};

TEST(parse_command_line_2, one_option_4_)
{
    {
        std::vector<std::string> cl_args({"executable", "-i", "9"});
        std::ostringstream out;
        std::ostringstream err;
        one_option_4 const s = boost::program_options_2::parse_command_line(
            cl_args, "A program.", out, err);
        EXPECT_TRUE(out.str().empty());
        EXPECT_TRUE(err.str().empty());
        EXPECT_EQ(s.iterations.size(), 1u);
        EXPECT_EQ(s.iterations[0].i, 9);
    }
    {
        std::vector<std::string> cl_args({"executable", "-i", "9", "--iters", "13"});
        std::ostringstream out;
        std::ostringstream err;
        one_option_4 const s = boost::program_options_2::parse_command_line(
            cl_args, "A program.", out, err);
        EXPECT_TRUE(out.str().empty());
        EXPECT_TRUE(err.str().empty());
        EXPECT_EQ(s.iterations.size(), 2u);
        EXPECT_EQ(s.iterations[0].i, 9);
        EXPECT_EQ(s.iterations[1].i, 13);
    }
}

struct[[= po2::cli]] one_positional_option_1
{
    // clang-format off
    [[= po2::opt("number of iterations")]]
    int iterations = 1;
    // clang-format on
};

TEST(parse_command_line_2, one_positional_option_1_)
{
    {
        std::vector<std::string> cl_args({"executable", "9"});
        std::ostringstream out;
        std::ostringstream err;
        one_positional_option_1 const s =
            boost::program_options_2::parse_command_line(
                cl_args, "A program.", out, err);
        EXPECT_TRUE(out.str().empty());
        EXPECT_TRUE(err.str().empty());
        EXPECT_EQ(s.iterations, 9);
    }
    {
        std::vector<std::string> cl_args({"executable", "4"});
        std::ostringstream out;
        std::ostringstream err;
        one_positional_option_1 const s =
            boost::program_options_2::parse_command_line(
                cl_args, "A program.", out, err);
        EXPECT_TRUE(out.str().empty());
        EXPECT_TRUE(err.str().empty());
        EXPECT_EQ(s.iterations, 4);
    }
}

void api_check()
{
    int argc = 1;
    {
        char ** argv = nullptr;
        [[maybe_unused]] one_option_1 const settings =
            boost::program_options_2::parse_command_line(
                argc, argv, "A program.");
    }
    {
        char const ** argv = nullptr;
        [[maybe_unused]] one_option_1 const settings =
            boost::program_options_2::parse_command_line(
                argc, argv, "A program.");
    }
    {
        wchar_t ** argv = nullptr;
        [[maybe_unused]] one_option_1 const settings =
            boost::program_options_2::parse_command_line(
                argc, argv, "A program.");
    }
    {
        wchar_t const ** argv = nullptr;
        [[maybe_unused]] one_option_1 const settings =
            boost::program_options_2::parse_command_line(
                argc, argv, "A program.");
    }
    {
        char8_t ** argv = nullptr;
        [[maybe_unused]] one_option_1 const settings =
            boost::program_options_2::parse_command_line(
                argc, argv, "A program.");
    }
    {
        char8_t const ** argv = nullptr;
        [[maybe_unused]] one_option_1 const settings =
            boost::program_options_2::parse_command_line(
                argc, argv, "A program.");
    }
    {
        char16_t ** argv = nullptr;
        [[maybe_unused]] one_option_1 const settings =
            boost::program_options_2::parse_command_line(
                argc, argv, "A program.");
    }
    {
        char16_t const ** argv = nullptr;
        [[maybe_unused]] one_option_1 const settings =
            boost::program_options_2::parse_command_line(
                argc, argv, "A program.");
    }
    {
        char32_t ** argv = nullptr;
        [[maybe_unused]] one_option_1 const settings =
            boost::program_options_2::parse_command_line(
                argc, argv, "A program.");
    }
    {
        char32_t const ** argv = nullptr;
        [[maybe_unused]] one_option_1 const settings =
            boost::program_options_2::parse_command_line(
                argc, argv, "A program.");
    }
}
