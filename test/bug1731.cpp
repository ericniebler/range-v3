// Reproduce Xlib.h's macros without requiring X11 development headers in CI.
#define Bool int
#define Status int
#define True 1
#define False 0

#include <type_traits>
#include <vector>
#include <range/v3/all.hpp>

#include "simple_test.hpp"

int main()
{
    // The client's macro definitions must remain intact.
    static_assert(True == 1 && False == 0, "");
    static_assert(std::is_same<Bool, int>::value, "");
    static_assert(std::is_same<Status, int>::value, "");

    std::vector<int> lhs{1, 2, 3};
    std::vector<int> rhs{2, 3, 4};
    auto values = ranges::views::all(lhs);
    CHECK(!values.empty());
    CHECK(values.front() == 1);
    CHECK(values.back() == 3);

    auto sums = ranges::views::transform(lhs, rhs, [](int a, int b) { return a + b; });
    CHECK(sums.size() == 3u);
    auto const & const_sums = sums;
    CHECK(const_sums.size() == 3u);
    CHECK(sums.front() == 3);
    CHECK(sums.back() == 7);
    return test_result();
}
