// Copyright (C) 2020 T. Zachary Laine
//
// Distributed under the Boost Software License, Version 1.0. (See
// accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
#ifndef BOOST_PROGRAM_OPTIONS_2_FWD_HPP
#define BOOST_PROGRAM_OPTIONS_2_FWD_HPP

#include <boost/program_options_2/config.hpp>

#include <boost/container/small_vector.hpp>

#include <string>


namespace boost { namespace program_options_2 {

    struct configuration;

    /** The type that must be returned from any invocable that can be used as
        a validator. */
    struct validation_result
    {
        bool valid = true;
        std::string error;
    };

    /** Represents the absence of a type in numerous places in
        program_options_2. */
    struct no_value
    {};

    namespace detail {
        enum struct parse_option_error {
            none,

            unknown_arg,
            wrong_number_of_args,
            cannot_parse_arg,
            no_such_choice,
            extra_positional,
            missing_positional,
            too_many_mutually_exclusives,
            expected_command,
            repeated_option,
            command_before_positional,
            combined_short_option_taking_args_not_last,
            unknown_combined_short_options,

            // This one must come last, to match
            // configuration::parse_errors.
            validation_error
        };

        struct parse_option_result
        {
            enum next_t {
                match_keep_parsing,
                no_match_keep_parsing,
                stop_parsing,
            };

            explicit operator bool() const { return next != stop_parsing; }

            next_t next = no_match_keep_parsing;
            parse_option_error error = parse_option_error::none;
        };

        struct printed_names_and_desc
        {
            printed_names_and_desc() = default;
            printed_names_and_desc(
                std::string printed_names,
                std::string desc,
                int estimated_width) :
                printed_names(std::move(printed_names)),
                desc(desc),
                estimated_width(estimated_width)
            {}
            std::string printed_names;
            std::string desc;
            int estimated_width;
        };

        using printed_section_vec =
            boost::container::small_vector<printed_names_and_desc, 32>;

        using all_printed_sections = boost::container::
            small_vector<std::pair<std::string, printed_section_vec>, 4>;
    }

}}

#endif
