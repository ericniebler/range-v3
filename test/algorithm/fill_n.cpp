// Range v3 library
//
//  Copyright Eric Niebler 2014
//
//  Use, modification and distribution is subject to the
//  Boost Software License, Version 1.0. (See accompanying
//  file LICENSE_1_0.txt or copy at
//  http://www.boost.org/LICENSE_1_0.txt)
//
// Project home: https://github.com/ericniebler/range-v3

//===----------------------------------------------------------------------===//
//
//                     The LLVM Compiler Infrastructure
//
// This file is dual licensed under the MIT and the University of Illinois Open
// Source Licenses. See LICENSE.TXT for details.
//
//===----------------------------------------------------------------------===//

#include <range/v3/algorithm/fill_n.hpp>

#include "../simple_test.hpp"

constexpr bool test_constexpr()
{
    int values[] = {1, 2, 3, 4};
    STATIC_CHECK_RETURN(ranges::fill_n(values + 1, 0, 5) == values + 1);
    STATIC_CHECK_RETURN(values[1] == 2);
    STATIC_CHECK_RETURN(ranges::fill_n(values + 1, 2, 5) == values + 3);
    STATIC_CHECK_RETURN(values[0] == 1);
    STATIC_CHECK_RETURN(values[1] == 5);
    STATIC_CHECK_RETURN(values[2] == 5);
    STATIC_CHECK_RETURN(values[3] == 4);
    return true;
}

int main()
{
    STATIC_CHECK(test_constexpr());
    return ::test_result();
}
