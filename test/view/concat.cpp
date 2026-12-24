// Range v3 library
//
//  Copyright Eric Niebler 2014-present
//
//  Use, modification and distribution is subject to the
//  Boost Software License, Version 1.0. (See accompanying
//  file LICENSE_1_0.txt or copy at
//  http://www.boost.org/LICENSE_1_0.txt)
//
// Project home: https://github.com/ericniebler/range-v3

#include <array>
#include <list>
#include <vector>
#include <range/v3/core.hpp>
#include <range/v3/view/concat.hpp>
#include <range/v3/view/subrange.hpp>
#include <range/v3/view/generate.hpp>
#include <range/v3/view/reverse.hpp>
#include <range/v3/view/remove_if.hpp>
#include <range/v3/view/take_while.hpp>
#include <range/v3/algorithm/equal.hpp>
#include <range/v3/utility/copy.hpp>
#include "../simple_test.hpp"
#include "../test_utils.hpp"

// An unsized sentinel even though its iterator is random access.
struct counting_sentinel
{
    int * end = nullptr;
    int * comparisons = nullptr;

    friend bool operator==(int * it, counting_sentinel s)
    {
        ++*s.comparisons;
        return it == s.end;
    }
    friend bool operator==(counting_sentinel s, int * it)
    {
        return it == s;
    }
    friend bool operator!=(int * it, counting_sentinel s)
    {
        return !(it == s);
    }
    friend bool operator!=(counting_sentinel s, int * it)
    {
        return !(it == s);
    }
};

// The const iteration of this view cannot find its end iterator in O(1).
struct const_noncommon_view : ranges::view_base
{
    int * first = nullptr;
    int * last = nullptr;

    const_noncommon_view() = default;
    const_noncommon_view(int * first_, int * last_)
      : first(first_), last(last_)
    {}

    int * begin()
    {
        return first;
    }
    int * end()
    {
        return last;
    }
    BidirectionalIterator<int const *> begin() const
    {
        return BidirectionalIterator<int const *>{first};
    }
    Sentinel<int const *, false> end() const
    {
        return Sentinel<int const *, false>{last};
    }
};

int main()
{
    using namespace ranges;

    std::vector<std::string> his_face{"this", "is", "his", "face"};
    std::vector<std::string> another_mess{"another", "fine", "mess"};
    auto joined = views::concat(his_face, another_mess);
    CPP_assert(view_<decltype(joined)>);
    CPP_assert(random_access_range<decltype(joined)>);
    static_assert(std::is_same<range_reference_t<decltype(joined)>, std::string &>::value, "");
    CHECK(joined.size() == 7u);
    CHECK((joined.end() - joined.begin()) == 7);
    ::check_equal(joined | views::reverse, {"mess", "fine", "another", "face", "his", "is", "this"});

    auto revjoin = joined | views::reverse;
    CHECK((revjoin.end() - revjoin.begin()) == 7);

    auto first = joined.begin();
    CHECK(*(first+0) == "this");
    CHECK(*(first+1) == "is");
    CHECK(*(first+2) == "his");
    CHECK(*(first+3) == "face");
    CHECK(*(first+4) == "another");
    CHECK(*(first+5) == "fine");
    CHECK(*(first+6) == "mess");

    CHECK(*(first) == "this");
    CHECK(*(first+=1) == "is");
    CHECK(*(first+=1) == "his");
    CHECK(*(first+=1) == "face");
    CHECK(*(first+=1) == "another");
    CHECK(*(first+=1) == "fine");
    CHECK(*(first+=1) == "mess");

    auto last = joined.end();
    CHECK(*(last-1) == "mess");
    CHECK(*(last-2) == "fine");
    CHECK(*(last-3) == "another");
    CHECK(*(last-4) == "face");
    CHECK(*(last-5) == "his");
    CHECK(*(last-6) == "is");
    CHECK(*(last-7) == "this");

    CHECK(*(last-=1) == "mess");
    CHECK(*(last-=1) == "fine");
    CHECK(*(last-=1) == "another");
    CHECK(*(last-=1) == "face");
    CHECK(*(last-=1) == "his");
    CHECK(*(last-=1) == "is");
    CHECK(*(last-=1) == "this");

    {
        const std::array<int, 3> a{{0, 1, 2}};
        const std::array<int, 2> b{{3, 4}};
        check_equal(views::concat(a, b), {0, 1, 2, 3, 4});

        auto odd = [](int i) { return i % 2 != 0; };
        auto even_filter = ranges::views::remove_if(odd);

        auto f_rng0 = a | even_filter;
        auto f_rng1 = b | even_filter;

        check_equal(views::concat(f_rng0, f_rng1), {0, 2, 4});
    }

    // Regression test for http://github.com/ericniebler/range-v3/issues/395.
    {
        int i = 0;
        auto rng = ranges::views::concat(ranges::views::generate([&]{ return i++; }))
            | ranges::views::take_while([](int j){ return j < 30; });
        CHECK(ranges::distance(ranges::begin(rng), ranges::end(rng)) == 30);
    }

    {
        int const rgi[] = {0,1,2,3};
        auto dv = [&]{ return debug_input_view<int const>{rgi}; };
        auto rng = views::concat(dv(), dv(), dv());
        ::check_equal(rng, {0,1,2,3,0,1,2,3,0,1,2,3});
    }

    // Regression for #535: decrementing across an earlier range must be O(1).
    {
        int a[] = {0, 1, 2};
        int b[] = {3, 4};
        using I = BidirectionalIterator<int *>;
        using S = Sentinel<int *, false>;
        auto noncommon = subrange<I, S>(I{a}, S{a + 3});
        auto prefix = views::concat(noncommon, b);
        CPP_assert(forward_range<decltype(prefix)>);
        CPP_assert(!bidirectional_range<decltype(prefix)>);
        check_equal(prefix, {0, 1, 2, 3, 4});

        auto noncommon_last = subrange<I, S>(I{b}, S{b + 2});
        auto suffix = views::concat(a, noncommon_last);
        CPP_assert(bidirectional_range<decltype(suffix)>);
        CPP_assert(!common_range<decltype(suffix)>);
        auto it = ranges::next(suffix.begin(), 3);
        CHECK(*--it == 2);

        std::list<int> c = {0, 1, 2};
        auto common_bidi = views::concat(c, b);
        CPP_assert(bidirectional_range<decltype(common_bidi)>);
        check_equal(common_bidi | views::reverse, {4, 3, 2, 1, 0});

        auto asymmetric = views::concat(const_noncommon_view{a, a + 3}, b);
        CPP_assert(random_access_range<decltype(asymmetric)>);
        CPP_assert(forward_range<decltype(asymmetric) const>);
        CPP_assert(!bidirectional_range<decltype(asymmetric) const>);
        check_equal(asymmetric | views::reverse, {4, 3, 2, 1, 0});
        auto const & const_asymmetric = asymmetric;
        check_equal(const_asymmetric, {0, 1, 2, 3, 4});

        auto single = views::concat(noncommon);
        CPP_assert(bidirectional_range<decltype(single)>);
        check_equal(single, {0, 1, 2});

        using SI = InputIterator<int *, true>;
        auto sized_input = subrange<SI>(SI{a}, SI{a + 3});
        auto concat_input = views::concat(sized_input, b);
        using CI = iterator_t<decltype(concat_input)>;
        CPP_assert(!forward_range<decltype(concat_input)>);
        CPP_assert(sized_sentinel_for<CI, CI>);
        auto before = concat_input.begin();
        auto after = ranges::next(before, 4);
        CHECK((after - before) == 4);
    }

    {
        int a[100] = {};
        int b[] = {100, 101};
        a[99] = 99;
        int comparisons = 0;
        counting_sentinel counted_end{a + 100, &comparisons};
        auto unsized = subrange<int *, counting_sentinel>(a, counted_end);
        auto unsized_prefix = views::concat(unsized, b);
        CPP_assert(forward_range<decltype(unsized_prefix)>);
        CPP_assert(!bidirectional_range<decltype(unsized_prefix)>);
        using UI = iterator_t<decltype(unsized_prefix)>;
        CPP_assert(!sized_sentinel_for<UI, UI>);

        auto unsized_last = views::concat(b, unsized);
        CPP_assert(random_access_range<decltype(unsized_last)>);
        auto at_boundary = unsized_last.begin() + 2;
        CHECK(*--at_boundary == 101);
        comparisons = 0;
        auto tail_it = at_boundary + 3;
        CHECK((tail_it - at_boundary) == 3);
        CHECK((at_boundary - tail_it) == -3);
        CHECK(comparisons == 0);

        // A sized range with a distinct, unsized sentinel still permits O(1)
        // end retrieval from begin() and size().
        auto sized = subrange<int *, counting_sentinel, subrange_kind::sized>(
            a, counted_end, 100);
        auto empty_prefix = subrange<int *, counting_sentinel, subrange_kind::sized>(
            a, counting_sentinel{a, &comparisons}, 0);
        auto sized_join = views::concat(sized, empty_prefix, b);
        CPP_assert(random_access_range<decltype(sized_join)>);
        CPP_assert(random_access_range<decltype(sized_join) const>);

        comparisons = 0;
        auto middle = sized_join.begin() + 100;
        CHECK(*middle == 100);
        CHECK(comparisons < 5);

        comparisons = 0;
        CHECK(*--middle == 99);
        CHECK(comparisons == 0);

        comparisons = 0;
        CHECK(*(middle + 2) == 101);
        CHECK(comparisons < 5);

        auto finish = sized_join.begin() + 102;
        CHECK(finish == sized_join.end());
        comparisons = 0;
        CHECK(*(finish - 3) == 99);
        CHECK(comparisons == 0);

        comparisons = 0;
        CHECK((finish - middle) == 3);
        CHECK((middle - finish) == -3);
        CHECK(comparisons == 0);
    }

    return test_result();
}
