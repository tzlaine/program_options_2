# Copyright (C) 2020 T. Zachary Laine
#
# Distributed under the Boost Software License, Version 1.0. (See
# accompanying file LICENSE_1_0.txt or copy at
# http://www.boost.org/LICENSE_1_0.txt)
include_directories(${CMAKE_HOME_DIRECTORY})

include(CTest)

enable_testing()

add_custom_target(run_examples COMMAND ${CMAKE_CTEST_COMMAND} -VV -C ${CMAKE_CFG_INTDIR})

macro(add_sample name)
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} program_options_2 ${Boost_LIBRARIES})
    if (CXX_STD LESS_EQUAL 26)
        set_property(TARGET ${name} PROPERTY CXX_STANDARD ${CXX_STD})
    endif()
    add_test(${name} ${CMAKE_CURRENT_BINARY_DIR}/${name})
endmacro()

add_sample(hello)
