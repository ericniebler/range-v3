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

// Some views cache an iterator into their base range. The cache must not survive a move
// or an assignment that throws after the base range has changed.

#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

#include <range/v3/core.hpp>
#include <range/v3/view/adjacent_remove_if.hpp>
#include <range/v3/view/chunk_by.hpp>
#include <range/v3/view/drop.hpp>
#include <range/v3/view/drop_exactly.hpp>
#include <range/v3/view/drop_last.hpp>
#include <range/v3/view/drop_while.hpp>
#include <range/v3/view/group_by.hpp>
#include <range/v3/view/remove_if.hpp>
#include <range/v3/view/slice.hpp>
#include <range/v3/view/sliding.hpp>
#include <range/v3/view/trim.hpp>

#include "../simple_test.hpp"
#include "../test_iterators.hpp"
#include "../test_utils.hpp"

RANGES_DIAGNOSTIC_IGNORE_DEPRECATED_DECLARATIONS // group_by

    namespace
{
    bool should_throw = false;

    // The elements of the view that was the target of the last throwing operation, or its
    // source if the operation was a move construction.
    int const * first = nullptr;
    int const * last = nullptr;

    // A view that owns its elements. Its move and assignment operations throw after they
    // have changed the elements.
    template<typename I, typename S>
    struct throwing_view : ranges::view_base
    {
        throwing_view() = default;
        explicit throwing_view(std::vector<int> data)
          : data_(std::move(data))
        {}
        throwing_view(throwing_view const &) = default;
        throwing_view(throwing_view && that)
          : data_(6)
        {
            data_.swap(that.data_);
            that.maybe_throw();
        }
        throwing_view & operator=(throwing_view const & that)
        {
            std::vector<int>(that.data_).swap(data_);
            maybe_throw();
            return *this;
        }
        throwing_view & operator=(throwing_view && that)
        {
            std::vector<int>(std::move(that.data_)).swap(data_);
            maybe_throw();
            return *this;
        }
        I begin() const
        {
            return I{data_.data()};
        }
        S end() const
        {
            return S{data_.data() + data_.size()};
        }

    private:
        void maybe_throw() const
        {
            if(!should_throw)
                return;
            first = data_.data();
            last = data_.data() + data_.size();
            throw std::runtime_error("throwing_view");
        }

        std::vector<int> data_;
    };

    using forward_view =
        throwing_view<ForwardIterator<int const *>, Sentinel<int const *>>;
    using bidi_view = throwing_view<BidirectionalIterator<int const *>,
                                    BidirectionalIterator<int const *>>;

    struct is_negative
    {
        bool operator()(int i) const
        {
            return i < 0;
        }
    };

    template<typename Fun>
    void check_throws(Fun fun)
    {
        bool caught = false;
        should_throw = true;
        try
        {
            fun();
        }
        catch(std::runtime_error const &)
        {
            caught = true;
        }
        should_throw = false;
        CHECK(caught);
    }

    void check_valid(int const & i)
    {
        CHECK(std::greater_equal<int const *>{}(&i, first));
        CHECK(std::less<int const *>{}(&i, last));
    }

    // adapt makes the view to test, and get returns an element that it finds with its
    // cache
    template<typename Base, typename Adapt, typename Get>
    void test_cache(Adapt adapt, Get get)
    {
        using V = decltype(adapt(Base{}));
        CPP_assert(ranges::view_<V>);

        V const other = adapt(Base{{0, 0, 2, 3, 5, 0}});
        {
            V v = adapt(Base{{0, 1, 2, 3, 4, 0}});
            (void)get(v);
            check_throws([&] { v = other; });
            check_valid(get(v));
        }
        {
            V v = adapt(Base{{0, 1, 2, 3, 4, 0}});
            V tmp = other;
            (void)get(v);
            check_throws([&] { v = std::move(tmp); });
            check_valid(get(v));
        }
        {
            V v = adapt(Base{{0, 1, 2, 3, 4, 0}});
            (void)get(v);
            check_throws([&] { V w = std::move(v); });
            check_valid(get(v));
        }
    }
} // namespace

int main()
{
    using namespace ranges;

    auto const front = [](auto & v) -> int const & { return *ranges::begin(v); };
    auto const second = [](auto & v) -> int const & {
        return *ranges::begin(*ranges::next(ranges::begin(v)));
    };
    auto const back = [](auto & v) -> int const & {
        return *ranges::prev(ranges::end(v));
    };

    test_cache<forward_view>(
        [](auto v) { return views::drop_while(std::move(v), is_negative{}); }, front);
    test_cache<forward_view>(
        [](auto v) { return views::remove_if(std::move(v), is_negative{}); }, front);
    test_cache<forward_view>(
        [](auto v) {
            return views::adjacent_remove_if(std::move(v), std::greater<int>{});
        },
        front);
    test_cache<bidi_view>([](auto v) { return views::trim(std::move(v), is_negative{}); },
                          front);
    test_cache<bidi_view>([](auto v) { return views::trim(std::move(v), is_negative{}); },
                          back);

    test_cache<forward_view>([](auto v) { return views::drop(std::move(v), 1); }, front);
    test_cache<forward_view>([](auto v) { return views::drop_exactly(std::move(v), 1); },
                             front);
    test_cache<forward_view>([](auto v) { return views::slice(std::move(v), 1, 3); },
                             front);
    test_cache<bidi_view>([](auto v) { return views::drop_last(std::move(v), 1); }, back);

    // These find the end of the view with the cached iterator. They walk past the last
    // element if it is not valid.
    auto const walk = [](auto & v) {
        auto i = ranges::begin(v);
        for(int n = 0; n != 6 && i != ranges::end(v); ++n)
            ++i;
        return i;
    };
    test_cache<forward_view>([](auto v) { return views::drop_last(std::move(v), 1); },
                             [&](auto & v) -> int const & { return *walk(v); });
    test_cache<forward_view>(
        [](auto v) { return views::sliding(std::move(v), 3); },
        [&](auto & v) -> int const & { return *ranges::begin(*walk(v)); });
    test_cache<bidi_view>([](auto v) { return views::sliding(std::move(v), 3); },
                          [](auto & v) -> int const & {
                              auto w = *ranges::prev(ranges::end(v));
                              return *ranges::begin(w);
                          });

    test_cache<forward_view>(
        [](auto v) { return views::chunk_by(std::move(v), std::less<int>{}); }, second);
    test_cache<forward_view>(
        [](auto v) { return views::group_by(std::move(v), std::less<int>{}); }, second);
    return ::test_result();
}
