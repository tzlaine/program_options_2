// Copyright (C) 2026 T. Zachary Laine
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
#include <boost/program_options_2/parse_command_line_2.hpp>

#include "ill_formed.hpp"

#include <gtest/gtest.h>


namespace po2 = boost::program_options_2;

struct[[= po2::cli]] flat_args
{
    // clang-format off

    // TODO: Need a way to specify mutally-exclusive groups.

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

    // TODO: Error when remainder is used with a non-sequence container.
    // Maybe also allow std::string{_view}?
    [[= po2::remainder("remaining_args", "unhandled arguments at the end of the command line")]]
    std::vector<std::string_view> remainder;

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

// TODO: Operations needed/to be tested: 1) parse from command line only; 2)
// print help message; 3) save response file (text and json); and 4) parse
// from response file + command line (command line duplicates win).

TEST(parse_command_line_1, basic)
{
    std::vector<std::string> cl_args({"executable", "arg0", "arg1"});
    std::ostringstream os;
    flat_args const args =
        boost::program_options_2::parse_command_line(cl_args, "A program.", os);
}
