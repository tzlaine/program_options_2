// Copyright (C) 2026 T. Zachary Laine
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
#include <boost/program_options_2/parse_command_line_2.hpp>
#include <boost/parser/parser.hpp>

#include <gtest/gtest.h>


namespace po2 = boost::program_options_2;

#if 0
struct my_int
{
    int i = 0;
};
struct my_float
{
    float f = 0.0f;
};
struct my_double
{
    double d = 0.0;
};

template<typename T>
struct maker
{
    template<typename... Args>
    T operator()(Args &&... args) const
    {
        return T{(Args &&)args...};
    }
};

template<typename T>
constexpr maker<T> make;

constexpr auto my_int_p =
    boost::parser::transform(make<my_int>)[boost::parser::int_];

constexpr boost::parser::rule<struct my_float_parser, float> my_float_rule =
    "my_float";
constexpr auto my_float_rule_def = boost::parser::int_;
BOOST_PARSER_DEFINE_RULES(my_float_rule);

template<>
constexpr auto po2::custom_argument_parser_for<my_int> = my_int_p;
template<>
constexpr auto po2::custom_argument_parser_for<my_float> = my_float_rule;
template<>
constexpr auto po2::custom_argument_parser_for<my_double> = 1.0;

TEST(v2_dtl, v2_dtl_is_valid_custom_arg_parser)
{
    static_assert(po2::v2_dtl::is_valid_custom_arg_parser<my_int>());
    static_assert(!po2::v2_dtl::is_valid_custom_arg_parser<my_float>());
    static_assert(!po2::v2_dtl::is_valid_custom_arg_parser<my_double>());
    static_assert(
        !po2::v2_dtl::is_valid_custom_arg_parser<std::vector<std::string>>());
}

TEST(v2_dtl, v2_dtl_separate_identifier_subparts_with)
{
    {
        EXPECT_EQ(po2::v2_dtl::separate_identifier_subparts_with<'-'>(""), "");
        EXPECT_EQ(po2::v2_dtl::separate_identifier_subparts_with<'_'>(""), "");
    }

    // from snake_case
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("x"), "x");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("x"), "x");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("_x"), "x");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("_x"), "x");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("x_"), "x");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("x_"), "x");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("_x_"), "x");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("_x_"), "x");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("foo"), "foo");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("foo"), "foo");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("foo_bar"),
            "foo-bar");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("foo_bar"),
            "foo_bar");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>(
                "m_foo_bar_baz_k"),
            "m-foo-bar-baz-k");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>(
                "m_foo_bar_baz_k"),
            "m_foo_bar_baz_k");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("a_b_c_d_e"),
            "a-b-c-d-e");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("a_b_c_d_e"),
            "a_b_c_d_e");
    }

    // from kabob-case
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("x"), "x");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("x"), "x");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("-x"), "x");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("-x"), "x");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("x-"), "x");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("x-"), "x");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("-x-"), "x");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("-x-"), "x");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("foo"), "foo");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("foo"), "foo");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("foo-bar"),
            "foo-bar");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("foo-bar"),
            "foo_bar");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>(
                "m-foo-bar-baz-k"),
            "m-foo-bar-baz-k");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>(
                "m-foo-bar-baz-k"),
            "m_foo_bar_baz_k");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("a-b-c-d-e"),
            "a-b-c-d-e");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("a-b-c-d-e"),
            "a_b_c_d_e");
    }

    // from camelCase
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("x"), "x");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("x"), "x");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("foo"), "foo");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("foo"), "foo");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("fooBar"),
            "foo-Bar");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("fooBar"),
            "foo_Bar");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("mFooBarBazK"),
            "m-Foo-Bar-Baz-K");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("mFooBarBazK"),
            "m_Foo_Bar_Baz_K");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("aaBaCaDaEa"),
            "aa-Ba-Ca-Da-Ea");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("aaBaCaDaEa"),
            "aa_Ba_Ca_Da_Ea");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>(
                "externABCSetting"),
            "extern-ABC-Setting");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>(
                "externABCSetting"),
            "extern_ABC_Setting");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("ABCSetting"),
            "ABC-Setting");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("ABCSetting"),
            "ABC_Setting");
    }

    // from PascalCase
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("X"), "X");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("X"), "X");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("Foo"), "Foo");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("Foo"), "Foo");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("FooBar"),
            "Foo-Bar");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("FooBar"),
            "Foo_Bar");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("MFooBarBazK"),
            "M-Foo-Bar-Baz-K");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("MFooBarBazK"),
            "M_Foo_Bar_Baz_K");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("AaBaCaDaEa"),
            "Aa-Ba-Ca-Da-Ea");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("AaBaCaDaEa"),
            "Aa_Ba_Ca_Da_Ea");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>(
                "ExternABCSetting"),
            "Extern-ABC-Setting");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>(
                "ExternABCSetting"),
            "Extern_ABC_Setting");
    }
    {
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'-'>("ABCSetting"),
            "ABC-Setting");
        EXPECT_EQ(
            po2::v2_dtl::separate_identifier_subparts_with<'_'>("ABCSetting"),
            "ABC_Setting");
    }
}
#endif

#define CONSTEVAL_TEST(e)                                                      \
    do {                                                                       \
        if (!(e))                                                              \
            throw std::runtime_error(#e);                                      \
    } while (false)

struct[[= po2::cli]] global_custom_help
{};

namespace ns_1 {
    struct[[= po2::cli]] custom_help
    {};
}

namespace ns_2 {
    struct[[= po2::cli]] custom_help
    {
        struct nested
        {};
    };

    po2::configuration const config{
        .help_names = "-h", .help_description = "Print help message"};
}

namespace ns_3 {
    struct[[= po2::cli]] custom_help
    {};

    po2::configuration const config{
        .help_names = "-h", .help_description = "Print help message"};
    po2::configuration const other_config;
}

TEST(v2_dtl, v2_dtl_namespace_of)
{
    consteval
    {
        constexpr auto ns = po2::v2_dtl::namespace_of(^^global_custom_help);
        CONSTEVAL_TEST(ns == ^^::);
    }
    consteval
    {
        constexpr auto ns = po2::v2_dtl::namespace_of(^^ns_1::custom_help);
        CONSTEVAL_TEST(ns == ^^ns_1);
    }
    consteval
    {
        constexpr auto ns = po2::v2_dtl::namespace_of(^^ns_2::custom_help);
        CONSTEVAL_TEST(ns == ^^ns_2);
    }
    consteval
    {
        constexpr auto ns =
            po2::v2_dtl::namespace_of(^^ns_2::custom_help::nested);
        CONSTEVAL_TEST(ns == ^^ns_2);
    }
}

TEST(v2_dtl, v2_dtl_constants_of_type)
{
    consteval
    {
        constexpr auto cs =
            po2::v2_dtl::constants_of_type<po2::configuration, ^^::>();
        CONSTEVAL_TEST(cs.empty());
    }
    consteval
    {
        constexpr auto cs =
            po2::v2_dtl::constants_of_type<po2::configuration, ^^ns_1>();
        CONSTEVAL_TEST(cs.empty());
    }
    consteval
    {
        constexpr auto cs =
            po2::v2_dtl::constants_of_type<po2::configuration, ^^ns_2>();
        CONSTEVAL_TEST(cs.size() == 1u);
    }
    consteval
    {
        constexpr auto cs =
            po2::v2_dtl::constants_of_type<po2::configuration, ^^ns_3>();
        CONSTEVAL_TEST(cs.size() == 2u);
    }
}

TEST(v2_dtl, v2_dtl_find_associated_config)
{
    {
        po2::configuration const * strs = nullptr;
        po2::v2_dtl::find_associated_config<^^global_custom_help>(strs);
        EXPECT_EQ(strs, nullptr);
    }
    {
        po2::configuration const * strs = nullptr;
        po2::v2_dtl::find_associated_config<^^ns_1::custom_help>(strs);
        EXPECT_EQ(strs, nullptr);
    }
    {
        po2::configuration const * strs = nullptr;
        po2::v2_dtl::find_associated_config<^^ns_2::custom_help>(strs);
        EXPECT_EQ(strs, &ns_2::config);
        EXPECT_EQ(strs->help_names, "-h");
        EXPECT_EQ(strs->help_description, "Print help message");
    }
    {
        po2::configuration const * strs = nullptr;
        po2::v2_dtl::find_associated_config<^^ns_3::custom_help>(strs);
        EXPECT_EQ(strs, nullptr);
    }
}
