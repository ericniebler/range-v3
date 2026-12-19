// Distributed under the Boost Software License, Version 1.0.
// (See accompanying file LICENSE.txt or copy at https://www.boost.org/LICENSE_1_0.txt)

#include <type_traits>
#include <meta/meta.hpp>

// ObjC++ also has a built-in type named id. The lazy alias must use meta::id.
static_assert(std::is_same<meta::_t<meta::lazy::id<int>>, meta::id<int>>::value, "");
