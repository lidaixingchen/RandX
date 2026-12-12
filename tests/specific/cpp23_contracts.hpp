#ifndef RANDX_TESTS_SPECIFIC_CPP23_CONTRACTS_HPP
#define RANDX_TESTS_SPECIFIC_CPP23_CONTRACTS_HPP

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <limits>
#include <list>
#include <locale>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include "doctest.h"
#include <ranges>
#include "../common/fixtures.hpp"
#include "../fixtures/sampling_type_contracts.hpp"

namespace RandXTest
{
namespace Cpp23Fixtures
{
template <class Container>
concept CanRandShuffle = requires(Container&& container) {
    RandX::RandShuffle(std::forward<Container>(container));
};

template <class Container>
concept CanRangesRandShuffle = requires(Container&& container) {
    RandX::ranges::RandShuffle(std::forward<Container>(container));
};

template <int N, class T, class Engine>
concept CanRandBits = requires(Engine& engine) {
    RandX::RandBits<N, T>(engine);
};

template <class T>
concept CanRandIntCEWithBounds = requires(T lower, T upper) {
    RandX::RandIntCE<T>(lower, upper);
};

template <class T>
concept CanRandIntCEWithMaximum = requires(T upper) {
    RandX::RandIntCE<T>(upper);
};

template <class Iterator>
concept CanIteratorRandElement = requires(Iterator first, Iterator last) {
    RandX::RandElement(first, last);
};

template <class Iterator>
concept CanIteratorRandElementWithEngine = requires(
    RandX::Xoshiro256StarStar& engine, Iterator first, Iterator last) {
    RandX::RandElement(engine, first, last);
};

struct NonSizedSentinel
{
    const int* end_ptr{ nullptr };
    std::size_t* comparisons{ nullptr };
    bool operator==(const int* value) const noexcept
    {
        if (comparisons) ++*comparisons;
        return value == end_ptr;
    }
};

struct NonCopyableType
{
    int val;
    explicit NonCopyableType(int value) : val(value) {}
    NonCopyableType(const NonCopyableType&) = delete;
    NonCopyableType& operator=(const NonCopyableType&) = delete;
    NonCopyableType(NonCopyableType&&) = default;
    NonCopyableType& operator=(NonCopyableType&&) = default;
};

struct CopyOnlyElement
{
    int value{};
    CopyOnlyElement() = default;
    explicit CopyOnlyElement(int item) : value(item) {}
    CopyOnlyElement(const CopyOnlyElement&) = default;
    CopyOnlyElement& operator=(const CopyOnlyElement&) = delete;
};

struct ModernRandomAccessIterator
{
    using value_type = int;
    using difference_type = std::ptrdiff_t;
    using iterator_concept = std::random_access_iterator_tag;

    int* current{nullptr};

    int& operator*() const { return *current; }
    int& operator[](difference_type offset) const { return current[offset]; }
    ModernRandomAccessIterator& operator++() { ++current; return *this; }
    ModernRandomAccessIterator operator++(int)
    {
        ModernRandomAccessIterator previous = *this;
        ++*this;
        return previous;
    }
    ModernRandomAccessIterator& operator--() { --current; return *this; }
    ModernRandomAccessIterator operator--(int)
    {
        ModernRandomAccessIterator previous = *this;
        --*this;
        return previous;
    }
    ModernRandomAccessIterator& operator+=(difference_type offset) { current += offset; return *this; }
    ModernRandomAccessIterator& operator-=(difference_type offset) { current -= offset; return *this; }

    friend ModernRandomAccessIterator operator+(ModernRandomAccessIterator iterator, difference_type offset)
    {
        iterator += offset;
        return iterator;
    }
    friend ModernRandomAccessIterator operator+(difference_type offset, ModernRandomAccessIterator iterator)
    {
        iterator += offset;
        return iterator;
    }
    friend ModernRandomAccessIterator operator-(ModernRandomAccessIterator iterator, difference_type offset)
    {
        iterator -= offset;
        return iterator;
    }
    friend difference_type operator-(ModernRandomAccessIterator first, ModernRandomAccessIterator last)
    {
        return first.current - last.current;
    }
    friend bool operator==(ModernRandomAccessIterator first, ModernRandomAccessIterator last)
    {
        return first.current == last.current;
    }
    friend bool operator!=(ModernRandomAccessIterator first, ModernRandomAccessIterator last)
    {
        return !(first == last);
    }
    friend bool operator<(ModernRandomAccessIterator first, ModernRandomAccessIterator last)
    {
        return first.current < last.current;
    }
    friend bool operator>(ModernRandomAccessIterator first, ModernRandomAccessIterator last)
    {
        return last < first;
    }
    friend bool operator<=(ModernRandomAccessIterator first, ModernRandomAccessIterator last)
    {
        return !(last < first);
    }
    friend bool operator>=(ModernRandomAccessIterator first, ModernRandomAccessIterator last)
    {
        return !(first < last);
    }
};

template <class Range>
concept CanRandElement = requires(Range&& range) {
    RandX::ranges::RandElement(std::forward<Range>(range));
};

template <class Range>
concept CanRangesRandElementWithEngine = requires(
    RandX::Xoshiro256StarStar& engine, Range&& range) {
    RandX::ranges::RandElement(engine, std::forward<Range>(range));
};

template <class Range>
concept CanRangesRandSample = requires(Range& range, std::ranges::range_difference_t<Range> count) {
    RandX::ranges::RandSample(range, count);
};

template <class Container>
concept CanLvalueContainerRandElement = requires(Container& container) {
    RandX::RandElement(container);
};

template <class Container>
concept CanRvalueContainerRandElement = requires(Container&& container) {
    RandX::RandElement(std::forward<Container>(container));
};

template <class Range, class T>
concept CanRangesRandFill = requires(Range&& range, T minimum, T maximum) {
    RandX::ranges::RandFill(std::forward<Range>(range), minimum, maximum);
};

template <class Iterator>
concept CanShuffleCE = requires(Iterator first, Iterator last) {
    RandX::ShuffleCE(first, last);
};

template <class Array>
concept CanShuffledArray = requires(Array&& values) {
    RandX::ShuffledArray(std::forward<Array>(values));
};

struct CopyOnlyMoveDisabled
{
    int value{};

    CopyOnlyMoveDisabled() = default;
    explicit CopyOnlyMoveDisabled(int initialValue) : value(initialValue) {}
    CopyOnlyMoveDisabled(const CopyOnlyMoveDisabled&) = default;
    CopyOnlyMoveDisabled(CopyOnlyMoveDisabled&&) = delete;
    CopyOnlyMoveDisabled& operator=(const CopyOnlyMoveDisabled&) = default;
};

struct MoveOnlyShuffleItem
{
    int value{};

    explicit MoveOnlyShuffleItem(int initialValue) : value(initialValue) {}
    MoveOnlyShuffleItem(const MoveOnlyShuffleItem&) = delete;
    MoveOnlyShuffleItem& operator=(const MoveOnlyShuffleItem&) = delete;
    MoveOnlyShuffleItem(MoveOnlyShuffleItem&&) = default;
    MoveOnlyShuffleItem& operator=(MoveOnlyShuffleItem&&) = default;
};

enum class NonNumericFillValue
{
    Item
};

inline constexpr std::size_t kCopyOnlyPopulationSize = 5;
inline constexpr std::size_t kCopyOnlySampleSize = 2;
inline constexpr std::size_t kShuffleArraySize = 3;
inline constexpr std::size_t kProxyShuffleSize = 6;
inline constexpr std::size_t kBooleanFillSize = 4;

using CopyOnlySampleItem = SamplingContractFixtures::NonDefaultReadOnlyCopyItem;
static_assert(CanRangesRandSample<std::vector<CopyOnlySampleItem>>,
    "the C++23 ranges adapter must retain the random-access copy-only path");
static_assert(!CanRangesRandSample<std::list<CopyOnlySampleItem>>,
    "the C++23 ranges adapter must constrain the reservoir path");
static_assert(std::is_copy_constructible_v<CopyOnlyMoveDisabled>);
static_assert(!std::is_move_constructible_v<CopyOnlyMoveDisabled>);
static_assert(CanRandIntCEWithBounds<std::uint64_t>);
static_assert(CanRandIntCEWithMaximum<std::uint64_t>);
static_assert(CanShuffleCE<int*>);
static_assert(!CanShuffleCE<const int*>);
static_assert(CanShuffleCE<std::vector<bool>::iterator>);
static_assert(CanShuffleCE<MoveOnlyShuffleItem*>);
static_assert(CanShuffledArray<std::array<int, kShuffleArraySize>>);
static_assert(!CanShuffledArray<std::array<const int, kShuffleArraySize>>);
static_assert(CanShuffledArray<std::array<MoveOnlyShuffleItem, kShuffleArraySize>>);
static_assert(CanRangesRandFill<std::vector<int>&, int>);
static_assert(CanRangesRandFill<std::vector<double>&, double>);
static_assert(!CanRangesRandFill<std::array<bool, kBooleanFillSize>&, bool>);
static_assert(!CanRangesRandFill<std::vector<bool>&, bool>);
static_assert(!CanRangesRandFill<std::vector<NonNumericFillValue>&, NonNumericFillValue>);

template <class Iterator>
concept CanIteratorRandSample = requires(
    Iterator first, Iterator last, typename std::iterator_traits<Iterator>::difference_type count) {
    RandX::RandSample(first, last, count);
};

template <class Iterator>
concept CanIteratorRandSampleWithEngine = requires(
    RandX::Xoshiro256StarStar& engine, Iterator first, Iterator last,
    typename std::iterator_traits<Iterator>::difference_type count) {
    RandX::RandSample(engine, first, last, count);
};

template <class Container>
concept CanContainerRandSample = requires(const Container& container) {
    RandX::RandSample(container, std::size_t{});
};

template <class Container>
concept CanContainerRandSampleWithEngine = requires(
    RandX::Xoshiro256StarStar& engine, const Container& container) {
    RandX::RandSample(engine, container, std::size_t{});
};

using CopyOnlyList = std::list<CopyOnlyMoveDisabled>;
using CopyOnlyVector = std::vector<CopyOnlyMoveDisabled>;
#if !defined(_MSC_VER)
static_assert(CanIteratorRandSample<CopyOnlyList::iterator>);
static_assert(CanIteratorRandSampleWithEngine<CopyOnlyList::iterator>);
static_assert(CanContainerRandSample<CopyOnlyVector>);
static_assert(CanContainerRandSampleWithEngine<CopyOnlyVector>);
static_assert(CanRangesRandSample<CopyOnlyList>);
#endif
static_assert(CanRandElement<CopyOnlyList&>);
static_assert(CanRangesRandElementWithEngine<CopyOnlyList&>);

using ProxySampleIterator = SamplingTypeFixtures::ProxySampleIterator;
using NonConvertibleProxyRange = SamplingTypeFixtures::NonConvertibleProxyRange;
using HeterogeneousEndContainer = SamplingTypeFixtures::HeterogeneousEndContainer;
using ReservoirProxyIterator = SamplingTypeFixtures::ReservoirProxyInputIterator;
using ReservoirProxyRange = SamplingTypeFixtures::ReservoirProxyRange;
static_assert(std::random_access_iterator<ProxySampleIterator>);
static_assert(std::ranges::random_access_range<const NonConvertibleProxyRange>);
static_assert(!std::is_convertible_v<
    SamplingTypeFixtures::ProxySampleReadProxy,
    SamplingTypeFixtures::ProxySampleValue>);
static_assert(!CanIteratorRandSample<ProxySampleIterator>);
static_assert(!CanIteratorRandSampleWithEngine<ProxySampleIterator>);
static_assert(!CanContainerRandSample<NonConvertibleProxyRange>);
static_assert(!CanContainerRandSampleWithEngine<NonConvertibleProxyRange>);
static_assert(CanLvalueContainerRandElement<NonConvertibleProxyRange>);
static_assert(!CanRvalueContainerRandElement<NonConvertibleProxyRange>);
static_assert(CanLvalueContainerRandElement<HeterogeneousEndContainer>);
static_assert(CanRvalueContainerRandElement<HeterogeneousEndContainer>);
static_assert(!CanRandElement<NonConvertibleProxyRange&>);
static_assert(!CanRangesRandElementWithEngine<NonConvertibleProxyRange&>);
static_assert(CanIteratorRandSample<std::vector<bool>::const_iterator>);
static_assert(CanIteratorRandSampleWithEngine<std::vector<bool>::const_iterator>);
static_assert(CanContainerRandSample<std::vector<bool>>);
static_assert(CanContainerRandSampleWithEngine<std::vector<bool>>);
static_assert(CanRangesRandSample<std::vector<bool>>);
static_assert(CanRandElement<std::vector<bool>&>);
static_assert(CanRangesRandElementWithEngine<std::vector<bool>&>);
static_assert(std::input_iterator<ReservoirProxyIterator>);
static_assert(std::ranges::sized_range<ReservoirProxyRange>);
static_assert(!std::is_copy_assignable_v<SamplingTypeFixtures::ReservoirProxyValue>);
static_assert(CanIteratorRandSample<ReservoirProxyIterator>);
static_assert(CanIteratorRandSampleWithEngine<ReservoirProxyIterator>);
static_assert(CanRangesRandSample<ReservoirProxyRange>);
static_assert(CanRandElement<ReservoirProxyRange&>);
static_assert(CanRangesRandElementWithEngine<ReservoirProxyRange&>);

#if defined(__SIZEOF_INT128__)
using SignedWideInteger = __int128;
using UnsignedWideInteger = unsigned __int128;
static_assert(!CanRandIntCEWithBounds<SignedWideInteger>);
static_assert(!CanRandIntCEWithMaximum<SignedWideInteger>);
static_assert(!CanRandIntCEWithBounds<UnsignedWideInteger>);
static_assert(!CanRandIntCEWithMaximum<UnsignedWideInteger>);
#endif
}
}

TEST_SUITE("专属/C++23/概念约束")
{
    using namespace RandXTest::Cpp23Fixtures;
    TEST_CASE("RandBits 编译期类型约束断言")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        static_assert(!CanRandBits<32, std::int32_t, RandX::Xoshiro256StarStar>);
        static_assert(!CanRandBits<64, std::int64_t, RandX::Xoshiro256StarStar>);
        static_assert(!CanRandBits<1, bool, RandX::Xoshiro256StarStar>);
        static_assert(!CanRandBits<0, std::uint32_t, RandX::Xoshiro256StarStar>);
        static_assert(!CanRandBits<65, std::uint64_t, RandX::Xoshiro256StarStar>);

    }
}

TEST_SUITE("专属/C++23/类型能力")
{
    using namespace RandXTest::Cpp23Fixtures;

    TEST_CASE("ranges 抽样支持显式删除移动的可复制元素")
    {
        std::list<CopyOnlyMoveDisabled> inputValues;
        std::array<CopyOnlyMoveDisabled, kCopyOnlyPopulationSize> containerValues{};
        for (std::size_t index = 0; index < kCopyOnlyPopulationSize; ++index)
        {
            const int value = static_cast<int>(index);
            inputValues.emplace_back(value);
            containerValues[index].value = value;
        }

        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        const auto defaultElement = RandX::ranges::RandElement(inputValues);
        CHECK((defaultElement.value >= 0
            && static_cast<std::size_t>(defaultElement.value) < kCopyOnlyPopulationSize));
#if !defined(_MSC_VER)
        const auto defaultSample = RandX::ranges::RandSample(inputValues, kCopyOnlySampleSize);
        REQUIRE(defaultSample.size() == kCopyOnlySampleSize);
        for (const auto& value : defaultSample)
            CHECK((value.value >= 0
                && static_cast<std::size_t>(value.value) < kCopyOnlyPopulationSize));
#endif

        RandX::Xoshiro256StarStar engine{ RandXTest::TestConstants::kDefaultEngineTestSeed };
        const auto explicitElement = RandX::ranges::RandElement(engine, inputValues);
        CHECK((explicitElement.value >= 0
            && static_cast<std::size_t>(explicitElement.value) < kCopyOnlyPopulationSize));

#if !defined(_MSC_VER)
        const auto containerDefaultSample = RandX::RandSample(containerValues, kCopyOnlySampleSize);
        REQUIRE(containerDefaultSample.size() == kCopyOnlySampleSize);
        for (const auto& value : containerDefaultSample)
            CHECK((value.value >= 0
                && static_cast<std::size_t>(value.value) < kCopyOnlyPopulationSize));
        const auto containerExplicitSample = RandX::RandSample(
            engine, containerValues, kCopyOnlySampleSize);
        REQUIRE(containerExplicitSample.size() == kCopyOnlySampleSize);
        for (const auto& value : containerExplicitSample)
            CHECK((value.value >= 0
                && static_cast<std::size_t>(value.value) < kCopyOnlyPopulationSize));
#endif
    }

    TEST_CASE("ShuffleCE 接受代理引用与仅移动元素")
    {
        constexpr std::uint64_t seed = RandXTest::TestConstants::kDefaultEngineTestSeed;
        const std::array<bool, kProxyShuffleSize> initialProxyValues{
            true, false, true, true, false, false };
        std::vector<bool> proxyValues(initialProxyValues.begin(), initialProxyValues.end());
        const auto trueCount = std::count(proxyValues.begin(), proxyValues.end(), true);
        RandX::ShuffleCE<std::vector<bool>::iterator, seed>(proxyValues.begin(), proxyValues.end());
        CHECK(std::count(proxyValues.begin(), proxyValues.end(), true) == trueCount);

        std::array<MoveOnlyShuffleItem, kShuffleArraySize> values{
            MoveOnlyShuffleItem{ 0 }, MoveOnlyShuffleItem{ 1 }, MoveOnlyShuffleItem{ 2 }};
        RandX::ShuffleCE<decltype(values.begin()), seed>(values.begin(), values.end());
        auto shuffled = RandX::ShuffledArray(std::move(values));

        std::array<int, kShuffleArraySize> observed{};
        for (std::size_t index = 0; index < shuffled.size(); ++index)
            observed[index] = shuffled[index].value;
        std::sort(observed.begin(), observed.end());
        CHECK((observed == std::array<int, kShuffleArraySize>{ 0, 1, 2 }));
    }
}

TEST_SUITE("专属/C++23/编译期")
{
    TEST_CASE("RandIntCE 整数类型约束排除 bool")
    {
        using namespace RandXTest::Cpp23Fixtures;
        static_assert(!CanRandIntCEWithBounds<bool>);
        static_assert(!CanRandIntCEWithMaximum<bool>);
        static_assert(CanRandIntCEWithBounds<int>);
        static_assert(CanRandIntCEWithMaximum<char>);

        constexpr char lowerCharacter = 'A';
        constexpr char upperCharacter = 'Z';
        constexpr std::uint64_t characterSeed = RandXTest::TestConstants::kDefaultEngineTestSeed;
        constexpr char rangedCharacter = RandX::RandIntCE<char, characterSeed>(
            lowerCharacter, upperCharacter);
        constexpr char maximumCharacter = RandX::RandIntCE<char, characterSeed>(upperCharacter);
        static_assert(rangedCharacter >= lowerCharacter && rangedCharacter <= upperCharacter);
        static_assert(maximumCharacter >= char{0} && maximumCharacter <= upperCharacter);

    }
    TEST_CASE("RandIntCE 64位无符号整数全范围有效生成")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        constexpr std::uint64_t v1 = RandX::RandIntCE<std::uint64_t, 12345ULL>(0ULL, std::numeric_limits<std::uint64_t>::max());
        constexpr std::uint64_t v2 = RandX::RandIntCE<std::uint64_t, 67890ULL>(0ULL, std::numeric_limits<std::uint64_t>::max());
        CHECK(v1 != 0ULL);
        CHECK(v2 != 0ULL);
        CHECK(v1 != v2);

    }
#if !defined(_MSC_VER) || defined(__SIZEOF_INT128__)
    TEST_CASE("RandIntCE constexpr")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        constexpr int v = RandX::RandIntCE(0, 100);
        static_assert(v == 61);
        static_assert(RandX::RandIntCE<int, 42>(1, 6) >= 1);
        static_assert(RandX::RandIntCE<int, 42>(1, 6) <= 6);
        CHECK(v == 61);

    }
#endif
    TEST_CASE("ShuffleCE constexpr 洗牌")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        constexpr auto shuffled = [] {
            std::array<int, 10> a = { 0,1,2,3,4,5,6,7,8,9 };
            RandX::ShuffleCE(a.begin(), a.end());
            return a;
        }();
        // 验证是排列：排序后等于原序列
        static_assert([](std::array<int, 10> s) {
            for (int i = 0; i < 10; ++i)
                for (int j = i + 1; j < 10; ++j)
                    if (s[j] < s[i]) { auto t = s[i]; s[i] = s[j]; s[j] = t; }
            return s == std::array{ 0,1,2,3,4,5,6,7,8,9 };
        }(shuffled));
        // 验证确实被打乱了（极大概率不等）
        static_assert(shuffled != std::array{ 0,1,2,3,4,5,6,7,8,9 });

    }
    TEST_CASE("ShuffledArray 自定义 Seed 生成不同编译期结果")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        constexpr std::array<int, 5> arr = { 1, 2, 3, 4, 5 };
        constexpr auto res1 = RandX::ShuffledArray<int, 5, 11111ULL>(arr);
        constexpr auto res2 = RandX::ShuffledArray<int, 5, 99999ULL>(arr);
        CHECK(res1 != res2);

    }
}

TEST_SUITE("专属/C++23/范围")
{
    TEST_CASE("权重分布与索引抽样支持按值转换的前向视图")
    {
        constexpr std::array weights{0, 3, 0, 5};
        const auto view = weights | std::views::transform([](int value) { return static_cast<double>(value); });
        static_assert(std::ranges::forward_range<const decltype(view)>);
        RandX::WeightedIndexDistribution distribution(view);
        RandX::Xoshiro256StarStar actual{RandXTest::TestConstants::kDefaultEngineTestSeed};
        auto reference = actual;
        CHECK(distribution(actual) == RandX::RandWeighted(reference, weights));
        constexpr std::size_t request = 1;
        CHECK(RandX::RandWeightedSampleIndices(actual, view, request)
            == RandX::RandWeightedSampleIndices(reference, weights, request));
        CHECK(actual.serialize() == reference.serialize());
    }

    using namespace RandXTest::Cpp23Fixtures;
    TEST_CASE("RandElement 范围路径按实际访问分支约束复制能力")
    {
        using namespace RandXTest::Cpp23Fixtures;
        using InputRange = std::list<CopyOnlyElement>;
        using RandomAccessRange = std::vector<CopyOnlyElement>;
        using InputIterator = std::ranges::iterator_t<InputRange>;
        using RandomAccessIterator = std::ranges::iterator_t<RandomAccessRange>;
        static_assert(!CanIteratorRandElement<InputIterator>);
        static_assert(!CanIteratorRandElementWithEngine<InputIterator>);
        static_assert(CanIteratorRandElement<RandomAccessIterator>);
        static_assert(CanIteratorRandElementWithEngine<RandomAccessIterator>);
        static_assert(!CanRandElement<InputRange&>);
        static_assert(!CanRangesRandElementWithEngine<InputRange&>);
        static_assert(CanRandElement<RandomAccessRange&>);
        static_assert(CanRangesRandElementWithEngine<RandomAccessRange&>);

        constexpr int firstValue = 17;
        constexpr int secondValue = 23;
        constexpr int thirdValue = 31;
        RandomAccessRange population;
        population.emplace_back(firstValue);
        population.emplace_back(secondValue);
        population.emplace_back(thirdValue);

        const auto defaultIterator = RandX::RandElement(population.cbegin(), population.cend());
        REQUIRE(defaultIterator != population.cend());
        const auto defaultValue = RandX::ranges::RandElement(population);
        CHECK((defaultValue.value == firstValue
            || defaultValue.value == secondValue || defaultValue.value == thirdValue));

        RandX::Xoshiro256StarStar engine(RandXTest::TestConstants::kDefaultEngineTestSeed);
        const auto explicitIterator = RandX::RandElement(engine, population.cbegin(), population.cend());
        REQUIRE(explicitIterator != population.cend());
        const auto explicitValue = RandX::ranges::RandElement(engine, population);
        CHECK((explicitValue.value == firstValue
            || explicitValue.value == secondValue || explicitValue.value == thirdValue));

    }
    TEST_CASE("RandElement 支持 iota 的宽差值和独立哨兵")
    {
        using Index = std::uint64_t;
        constexpr long long First = 0;
        constexpr long long Last = 10;
        constexpr long long Limit = Last - 1;
        const auto seed = RandXTest::TestConstants::kDefaultEngineTestSeed;
        auto population = std::views::iota(First, Last);
        auto unsized = population | std::views::take_while([](long long value) { return value < Limit; });
        using Diff = std::ranges::range_difference_t<decltype(population)>;
        using Draw = std::conditional_t<std::is_integral_v<Diff> &&
            std::numeric_limits<Diff>::digits <= std::numeric_limits<Index>::digits, Diff, Index>;
        static_assert(!std::ranges::sized_range<decltype(unsized)>);
        RandX::Xoshiro256StarStar expected(seed);
        const auto expectedIndex = RandX::RandInt<Draw>(expected, Draw{0}, static_cast<Draw>(Last - First - 1));
        RandX::Reseed(seed);
        CHECK(RandX::ranges::RandElement(population) == First + static_cast<long long>(expectedIndex));
        CHECK(RandX::DefaultEngine() == expected);

        RandX::Xoshiro256StarStar engine(seed);
        const auto selected = RandX::RandElement(engine, population.begin(), population.end());
        CHECK(*selected == First + static_cast<long long>(expectedIndex));
        CHECK(engine == expected);

        long long expectedValue = First;
        expected = RandX::Xoshiro256StarStar{seed};
        for (auto value = First + 1; value < Limit; ++value)
        {
            if (RandX::RandInt<Draw>(expected, Draw{0}, static_cast<Draw>(value - First)) == 0)
                expectedValue = value;
        }
        RandX::Reseed(seed);
        CHECK(RandX::ranges::RandElement(unsized) == expectedValue);
        CHECK(RandX::DefaultEngine() == expected);
        engine = RandX::Xoshiro256StarStar{seed};
        CHECK(RandX::ranges::RandElement(engine, unsized) == expectedValue);
        CHECK(engine == expected);

        const auto state = engine;
        CHECK_THROWS_AS((void)RandX::RandElement(engine, population.end(), population.begin()), std::invalid_argument);
        CHECK(engine == state);
    }

    TEST_CASE("RandElement 与 views::filter 组合")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        std::vector<int> v = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
        auto evens = v | std::views::filter([](int x) { return x % 2 == 0; });
        for (int i = 0; i < RandXTest::TestConstants::kConvenienceTrials100; ++i)
        {
            int x = RandX::ranges::RandElement(evens);
            CHECK(x % 2 == 0);
            CHECK(x >= 2);
            CHECK(x <= 10);
        }

    }
    TEST_CASE("RandElement 容器直传返回值拷贝")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        std::vector<int> v = { 10, 20, 30, 40, 50 };
        for (int i = 0; i < RandXTest::TestConstants::kConvenienceTrials100; ++i)
        {
            int x = RandX::ranges::RandElement(v);
            CHECK((x == 10 || x == 20 || x == 30 || x == 40 || x == 50));
        }

    }
    TEST_CASE("RandFill 模板推导 double")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        std::vector<double> buf(100);
        RandX::ranges::RandFill(buf, 0.0, 1.0);
        for (double x : buf)
        {
            CHECK(x >= 0.0);
            CHECK(x <= 1.0);
        }

    }
    TEST_CASE("RandFill 模板推导 float")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        std::vector<float> buf(100);
        RandX::ranges::RandFill(buf, 0.0f, 1.0f);
        for (float x : buf)
        {
            CHECK(x >= 0.0f);
            CHECK(x <= 1.0f);
        }

    }
    TEST_CASE("RandFill 模板推导 int")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        std::vector<int> buf(100);
        RandX::ranges::RandFill(buf, 0, 99);
        for (int x : buf)
        {
            CHECK(x >= 0);
            CHECK(x <= 99);
        }

    }
#if defined(__SIZEOF_INT128__)
    TEST_CASE("RandSample iota_view 的 128 位差值长度边界")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        using WideDiff = __int128;
        constexpr int IndexBits = std::numeric_limits<std::uint64_t>::digits;
        constexpr WideDiff ExtraLength = 5;
        constexpr WideDiff Length = (WideDiff{1} << IndexBits) + ExtraLength;
        const auto population = std::views::iota(WideDiff{0}, Length);
        RandX::Xoshiro256StarStar engine(RandX::DefaultSeed);
        const auto original = engine;
        CHECK(RandX::RandSample(engine, population, std::size_t{0}).empty());
        REQUIRE_THROWS_AS((void)RandX::RandSample(engine, population, std::size_t{1}), std::length_error);
        CHECK_THROWS_AS((void)RandX::RandSample(engine, population.begin(), population.end(), Length), std::length_error);
        CHECK(engine == original);
        RandX::Reseed(RandX::DefaultSeed);
        CHECK_THROWS_AS((void)RandX::RandSample(population, std::size_t{1}), std::length_error);
        CHECK_THROWS_AS((void)RandX::RandSample(population.begin(), population.end(), WideDiff{1}), std::length_error);
        CHECK_THROWS_AS((void)RandX::RandElement(engine, population.begin(), population.end()), std::length_error);
        CHECK_THROWS_AS((void)RandX::ranges::RandElement(population), std::length_error);
        CHECK(engine == original);
        CHECK(RandX::DefaultEngine() == original);

    }
#endif
    TEST_CASE("RandSample 容器版支持非 common random_access_range 与引擎重载")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        auto population = std::views::iota(0, 10L);
        static_assert(std::ranges::random_access_range<decltype(population)>);
        static_assert(std::ranges::sized_range<decltype(population)>);
        static_assert(!std::ranges::common_range<decltype(population)>);

        auto sample = RandX::RandSample(population, std::size_t{3});
        CHECK(sample.size() == 3);
        for (int val : sample)
        {
            CHECK(val >= 0);
            CHECK(val < 10);
        }
        std::set<int> unique_vals(sample.begin(), sample.end());
        CHECK(unique_vals.size() == 3);

        RandX::Xoshiro256StarStar rng(12345);
        auto sample_engine = RandX::RandSample(rng, population, std::size_t{4});
        CHECK(sample_engine.size() == 4);
        for (int val : sample_engine)
        {
            CHECK(val >= 0);
            CHECK(val < 10);
        }

    }
    TEST_CASE("RandSample 容器直传")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        std::vector<int> v = { 0,1,2,3,4,5,6,7,8,9 };
        auto s = RandX::ranges::RandSample(v, 3);
        CHECK(s.size() == 3);
        for (int x : s)
        {
            CHECK(x >= 0);
            CHECK(x <= 9);
            CHECK(std::find(v.begin(), v.end(), x) != v.end());
        }
        // 无放回：3 个元素互不相同
        CHECK(s[0] != s[1]);
        CHECK(s[0] != s[2]);
        CHECK(s[1] != s[2]);

    }
    TEST_CASE("RandSample 迭代器版支持 128 位 difference_type (iota_view)")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        auto pop = std::views::iota(0LL, 100LL);
        auto sample = RandX::RandSample(pop.begin(), pop.end(), 5);
        CHECK(sample.size() == 5);
        for (long long val : sample)
        {
            CHECK(val >= 0LL);
            CHECK(val < 100LL);
        }

        RandX::Xoshiro256StarStar rng(12345);
        auto sample_engine = RandX::RandSample(rng, pop.begin(), pop.end(), 4);
        CHECK(sample_engine.size() == 4);
        for (long long val : sample_engine)
        {
            CHECK(val >= 0LL);
            CHECK(val < 100LL);
        }

    }
    TEST_CASE("RandShuffle 容器直传保持元素集合")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        std::vector<int> v = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
        std::vector<int> orig = v;
        RandX::ranges::RandShuffle(v);
        // 排序后应与原集合一致
        std::sort(v.begin(), v.end());
        CHECK(v == orig);

    }
    TEST_CASE("Sentinels 与 Ranges 概念约束诊断")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        std::vector<int> src = { 10, 20, 30, 40, 50, 60 };
        auto counted_it = std::counted_iterator(src.begin(), 6);
        auto sub_r = std::ranges::subrange(counted_it, std::default_sentinel);

        auto sample = RandX::ranges::RandSample(sub_r, 3);
        CHECK(sample.size() == 3);
        for (int val : sample)
        {
            CHECK(std::find(src.begin(), src.end(), val) != src.end());
        }

        auto elem = RandX::ranges::RandElement(sub_r);
        CHECK(std::find(src.begin(), src.end(), elem) != src.end());

        // 静态概念诊断验证：只读容器无法匹配 RandShuffle
        static_assert(!CanRandShuffle<const std::vector<int>&>);
        static_assert(!CanRangesRandShuffle<const std::vector<int>&>);

    }
    TEST_CASE("counted_iterator 与 default_sentinel 正常分派")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        std::vector<int> v = { 1, 2, 3, 4, 5 };
        auto r = std::ranges::subrange(
            std::counted_iterator(v.begin(), 3),
            std::default_sentinel
        );
        int elem = RandX::ranges::RandElement(r);
        CHECK((elem >= 1 && elem <= 3));

    }
    TEST_CASE("vector 与 list 基本 range 选取")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        std::vector<int> v = { 10, 20, 30, 40, 50 };
        int val_v = RandX::ranges::RandElement(v);
        CHECK((val_v >= 10 && val_v <= 50));

        std::list<int> l = { 100, 200, 300 };
        int val_l = RandX::ranges::RandElement(l);
        CHECK((val_l >= 100 && val_l <= 300));

        RandX::Xoshiro256StarStar rng{ 42 };
        int val_eng = RandX::ranges::RandElement(rng, v);
        CHECK((val_eng >= 10 && val_eng <= 50));

    }
    TEST_CASE("views::take_while 非 sized 哨兵正常分派")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        std::vector<int> v = { 1, 2, 3, 4, 10, 5 };
        auto tw = v | std::views::take_while([](int x) { return x < 5; });
        int elem = RandX::ranges::RandElement(tw);
        CHECK((elem >= 1 && elem <= 4));

        RandX::Xoshiro256StarStar rng{ 777 };
        int elem_eng = RandX::ranges::RandElement(rng, tw);
        CHECK((elem_eng >= 1 && elem_eng <= 4));

    }
    TEST_CASE("ranges RandElement 显式引擎支持标准与外部引擎")
    {
        using namespace RandXTest::SamplingCompileChecks;
        using ExternalEngine = ::SamplingExternalEngineFixtures::Engine;
        using namespace RandXTest::SamplingTypeFixtures;
        constexpr std::array<int, kSizedIndexedValueCount> population{
            kFirstSizedIndexedValue, kSecondSizedIndexedValue, kThirdSizedIndexedValue};
        const std::uint64_t seed = RandXTest::TestConstants::kDefaultEngineTestSeed;

        std::mt19937_64 standardRandomAccessEngine{seed};
        auto expectedStandardRandomAccessEngine = standardRandomAccessEngine;
        const std::size_t expectedStandardRandomAccessIndex =
            ExpectedRandElementRandomAccessIndex(expectedStandardRandomAccessEngine, population);
        const int standardRandomAccessElement = RandX::ranges::RandElement(
            standardRandomAccessEngine, population);
        CHECK(standardRandomAccessElement == population[expectedStandardRandomAccessIndex]);
        CHECK(std::find(population.begin(), population.end(), standardRandomAccessElement) != population.end());
        CheckRandElementEngineState(standardRandomAccessEngine, expectedStandardRandomAccessEngine);

        std::mt19937_64 standardInputEngine{seed};
        auto expectedStandardInputEngine = standardInputEngine;
        const int expectedStandardInputValue =
            ExpectedRandElementInputValue(expectedStandardInputEngine, population);
        std::list<int> standardInput{population.begin(), population.end()};
        const int standardInputElement = RandX::ranges::RandElement(
            standardInputEngine, standardInput);
        CHECK(standardInputElement == expectedStandardInputValue);
        CHECK(std::find(population.begin(), population.end(), standardInputElement) != population.end());
        CheckRandElementEngineState(standardInputEngine, expectedStandardInputEngine);

        ExternalEngine externalRandomAccessEngine{};
        auto expectedExternalRandomAccessEngine = externalRandomAccessEngine;
        const std::size_t expectedExternalRandomAccessIndex =
            ExpectedRandElementRandomAccessIndex(expectedExternalRandomAccessEngine, population);
        const int externalRandomAccessElement = RandX::ranges::RandElement(
            externalRandomAccessEngine, population);
        CHECK(externalRandomAccessElement == population[expectedExternalRandomAccessIndex]);
        CHECK(std::find(population.begin(), population.end(), externalRandomAccessElement) != population.end());
        CheckRandElementEngineState(externalRandomAccessEngine, expectedExternalRandomAccessEngine);

        const ExternalEngine constInputEngine{};
        const ExternalEngine expectedConstInputEngine{};
        const int expectedConstInputValue =
            ExpectedRandElementInputValue(expectedConstInputEngine, population);
        std::list<int> constEngineInput{population.begin(), population.end()};
        const int constInputElement = RandX::ranges::RandElement(
            constInputEngine, constEngineInput);
        CHECK(constInputElement == expectedConstInputValue);
        CHECK(std::find(population.begin(), population.end(), constInputElement) != population.end());
        CheckRandElementEngineState(constInputEngine, expectedConstInputEngine);
    }
    TEST_CASE("空范围抛出 invalid_argument")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        std::vector<int> empty_vec;
        CHECK_THROWS_AS((void)RandX::ranges::RandElement(empty_vec), std::invalid_argument);

        RandX::Xoshiro256StarStar rng{ 42 };
        CHECK_THROWS_AS((void)RandX::ranges::RandElement(rng, empty_vec), std::invalid_argument);

    }
    TEST_CASE("类型约束排斥不可拷贝与纯单遍输入范围")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        // 不可拷贝类型被约束排除
        static_assert(!RandXTest::Cpp23Fixtures::CanRandElement<std::vector<RandXTest::Cpp23Fixtures::NonCopyableType>&>);
        CHECK(!RandXTest::Cpp23Fixtures::CanRandElement<std::vector<RandXTest::Cpp23Fixtures::NonCopyableType>&>);

        // 纯单遍 input_range（istream_view）被约束排除
        static_assert(!RandXTest::Cpp23Fixtures::CanRandElement<std::ranges::istream_view<int>&>);
        CHECK(!RandXTest::Cpp23Fixtures::CanRandElement<std::ranges::istream_view<int>&>);

    }
    TEST_CASE("自定义随机访问迭代器搭配非 sized 哨兵")
    {
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        int arr[5] = { 11, 22, 33, 44, 55 };
        auto r = std::ranges::subrange(static_cast<const int*>(arr), RandXTest::Cpp23Fixtures::NonSizedSentinel{ arr + 5 });
        static_assert(std::random_access_iterator<const int*>);
        static_assert(!std::sized_sentinel_for<RandXTest::Cpp23Fixtures::NonSizedSentinel, const int*>);

        int elem = RandX::ranges::RandElement(r);
        CHECK((elem == 11 || elem == 22 || elem == 33 || elem == 44 || elem == 55));

        const std::size_t populationSize = std::size(arr);
        std::size_t comparisons = 0;
        auto counted = std::ranges::subrange(static_cast<const int*>(arr),
            RandXTest::Cpp23Fixtures::NonSizedSentinel{ arr + populationSize, &comparisons });
        RandX::Xoshiro256StarStar engine{ 42 };
        const auto sample = RandX::RandSample(engine, counted, populationSize);
        CHECK(sample == std::vector<int>(std::begin(arr), std::end(arr)));
        CHECK(comparisons == populationSize + 1);

    }
}

TEST_SUITE("专属/C++23/抽样")
{
    TEST_CASE("RandSample 实际实例化现代随机访问迭代器")
    {
        using Iterator = RandXTest::Cpp23Fixtures::ModernRandomAccessIterator;
        static_assert(std::random_access_iterator<Iterator>);

        constexpr std::size_t populationSize = 8;
        constexpr std::ptrdiff_t sampleCount = 4;
        std::array<int, populationSize> population{};
        for (std::size_t position = 0; position < population.size(); ++position)
            population[position] = static_cast<int>(position + 100);
        const Iterator first{population.data()};
        const Iterator last{population.data() + population.size()};

        const auto defaultSample = RandX::RandSample(first, last, sampleCount);
        REQUIRE(defaultSample.size() == static_cast<std::size_t>(sampleCount));
        std::set<int> selected(defaultSample.begin(), defaultSample.end());
        CHECK(selected.size() == defaultSample.size());
        for (const int value : defaultSample)
            CHECK(std::find(population.begin(), population.end(), value) != population.end());

        RandX::Xoshiro256StarStar engine(RandXTest::TestConstants::kDefaultEngineTestSeed);
        const auto explicitSample = RandX::RandSample(engine, first, last, sampleCount);
        REQUIRE(explicitSample.size() == static_cast<std::size_t>(sampleCount));
        for (const int value : explicitSample)
            CHECK(std::find(population.begin(), population.end(), value) != population.end());

        auto range = std::ranges::subrange(first, last);
        const auto rangeSample = RandX::ranges::RandSample(range, sampleCount);
        REQUIRE(rangeSample.size() == static_cast<std::size_t>(sampleCount));
        std::set<int> rangeSelected(rangeSample.begin(), rangeSample.end());
        CHECK(rangeSelected.size() == rangeSample.size());
        for (const int value : rangeSample)
            CHECK(std::find(population.begin(), population.end(), value) != population.end());

    }
    TEST_CASE("RandSample 接受仅复制值的可转换代理迭代器与 ranges"
        * doctest::skip(!RandXTest::SamplingTypeFixtures::kCopyOnlyVectorGrowthAvailable))
    {
        using namespace RandXTest::SamplingTypeFixtures;
        using Value = CopyOnlyProxyValue;
        using RandomAccessIterator = CopyOnlyProxyRandomAccessIterator;
        using RandomAccessRange = CopyOnlyProxyRandomAccessRange;
        using InputIterator = CopyOnlyProxyInputIterator;
        using InputRange = CopyOnlyProxyInputRange;
        constexpr std::size_t singleSampleCount = RandX::detail::SampleSingleValueCount;
        constexpr std::size_t bitmapPopulationSize = static_cast<std::size_t>(RandX::detail::SampleBitmapThresholdK);

        static_assert(std::random_access_iterator<RandomAccessIterator>);
        static_assert(std::ranges::random_access_range<RandomAccessRange>);
        static_assert(std::input_iterator<InputIterator>);
        static_assert(std::ranges::input_range<InputRange>);
        static_assert(std::is_copy_constructible_v<Value>);
        static_assert(!std::is_move_constructible_v<Value>);
        static_assert(std::convertible_to<CopyOnlyProxyReadProxy, Value>);
#if !defined(_MSVC_STL_VERSION)
        RandomAccessRange randomAccessPopulation(bitmapPopulationSize);
        const auto rangesSample = RandX::ranges::RandSample(
            randomAccessPopulation, static_cast<std::ptrdiff_t>(singleSampleCount));
        REQUIRE(rangesSample.size() == singleSampleCount);
        CHECK(rangesSample.front().value >= 0);
        CHECK(static_cast<std::size_t>(rangesSample.front().value) < bitmapPopulationSize);

        RandX::Xoshiro256StarStar engine(RandXTest::TestConstants::kDefaultEngineTestSeed);
        const auto explicitSample = RandX::RandSample(
            engine, randomAccessPopulation.begin(), randomAccessPopulation.end(),
            static_cast<std::ptrdiff_t>(singleSampleCount));
        REQUIRE(explicitSample.size() == singleSampleCount);
        CHECK(static_cast<std::size_t>(explicitSample.front().value) < bitmapPopulationSize);

        InputRange inputPopulation(kSizedIndexedValueCount);
        const auto inputRangesSample = RandX::ranges::RandSample(
            inputPopulation, static_cast<std::ptrdiff_t>(singleSampleCount));
        REQUIRE(inputRangesSample.size() == singleSampleCount);
        CHECK((inputRangesSample.front().value >= 0
            && static_cast<std::size_t>(inputRangesSample.front().value) < kSizedIndexedValueCount));
#endif
    }
    TEST_CASE("ranges 抽样支持异型终点并保留 vector<bool> 代理引用")
    {
        using NonConvertibleProxyRange = RandXTest::SamplingTypeFixtures::NonConvertibleProxyRange;
        using HeterogeneousEndContainer = RandXTest::SamplingTypeFixtures::HeterogeneousEndContainer;
        NonConvertibleProxyRange proxyRange;
        const auto proxy = RandX::RandElement(proxyRange);
        REQUIRE(proxy.source != nullptr);
        CHECK((proxy.source->value == RandXTest::SamplingTypeFixtures::kFirstSizedIndexedValue
            || proxy.source->value == RandXTest::SamplingTypeFixtures::kSecondSizedIndexedValue
            || proxy.source->value == RandXTest::SamplingTypeFixtures::kThirdSizedIndexedValue));

        HeterogeneousEndContainer heterogeneousEnd;
        const auto indexedHeterogeneousElement = RandX::RandElement(heterogeneousEnd);
        const auto iteratorSample = RandX::RandSample(
            heterogeneousEnd.begin(), heterogeneousEnd.end(), std::ptrdiff_t{2});
        const auto containerSample = RandX::RandSample(heterogeneousEnd, std::size_t{2});
        const auto rangesSample = RandX::ranges::RandSample(heterogeneousEnd, std::ptrdiff_t{2});
        CHECK(iteratorSample.size() == 2);
        CHECK(containerSample.size() == 2);
        CHECK(rangesSample.size() == 2);
        CHECK((indexedHeterogeneousElement == RandXTest::SamplingTypeFixtures::kFirstSizedIndexedValue
            || indexedHeterogeneousElement == RandXTest::SamplingTypeFixtures::kSecondSizedIndexedValue
            || indexedHeterogeneousElement == RandXTest::SamplingTypeFixtures::kThirdSizedIndexedValue));

        std::vector<bool> population{true, false, true, false};
        const auto randomAccessSample = RandX::RandSample(population, std::size_t{2});
        const auto rangesSampledBools = RandX::ranges::RandSample(population, std::ptrdiff_t{2});
        const bool rangesElement = RandX::ranges::RandElement(population);
        RandX::Xoshiro256StarStar engine(RandXTest::TestConstants::kDefaultEngineTestSeed);
        const auto engineRangesElement = RandX::ranges::RandElement(engine, population);
        CHECK(randomAccessSample.size() == 2);
        CHECK(rangesSampledBools.size() == 2);
        CHECK((rangesElement == true || rangesElement == false));
        CHECK((engineRangesElement == true || engineRangesElement == false));

        RandXTest::SamplingTypeFixtures::ReservoirProxyRange inputProxyRange;
        const auto rangesInputProxySample = RandX::ranges::RandSample(
            inputProxyRange, std::ptrdiff_t{1});
        const auto rangesInputProxyElement = RandX::ranges::RandElement(inputProxyRange);
        const auto engineRangesInputProxyElement = RandX::ranges::RandElement(engine, inputProxyRange);
        REQUIRE(rangesInputProxySample.size() == 1);
        CHECK((rangesInputProxyElement.value == RandXTest::SamplingTypeFixtures::kFirstSizedIndexedValue
            || rangesInputProxyElement.value == RandXTest::SamplingTypeFixtures::kSecondSizedIndexedValue
            || rangesInputProxyElement.value == RandXTest::SamplingTypeFixtures::kThirdSizedIndexedValue));
        CHECK((engineRangesInputProxyElement.value == RandXTest::SamplingTypeFixtures::kFirstSizedIndexedValue
            || engineRangesInputProxyElement.value == RandXTest::SamplingTypeFixtures::kSecondSizedIndexedValue
            || engineRangesInputProxyElement.value == RandXTest::SamplingTypeFixtures::kThirdSizedIndexedValue));

    }
    TEST_CASE("RandSample 实际实例化独立哨兵默认与显式入口")
    {
        constexpr std::size_t populationSize = RandX::detail::HashSetThresholdK * 2;
        constexpr std::ptrdiff_t sampleCount = 2;
        std::array<int, populationSize> population{};
        for (std::size_t position = 0; position < population.size(); ++position)
            population[position] = static_cast<int>(position);
        const int* first = population.data();
        std::size_t defaultComparisons = 0;
        const RandXTest::Cpp23Fixtures::NonSizedSentinel defaultLast{
            population.data() + population.size(), &defaultComparisons};
        static_assert(std::sentinel_for<RandXTest::Cpp23Fixtures::NonSizedSentinel, const int*>);
        static_assert(!std::sized_sentinel_for<RandXTest::Cpp23Fixtures::NonSizedSentinel, const int*>);

        const auto defaultSample = RandX::RandSample(first, defaultLast, sampleCount);
        REQUIRE(defaultSample.size() == static_cast<std::size_t>(sampleCount));
        CHECK(defaultComparisons == population.size() + 1);
        for (const int value : defaultSample)
            CHECK(std::find(population.begin(), population.end(), value) != population.end());

        std::size_t explicitComparisons = 0;
        const RandXTest::Cpp23Fixtures::NonSizedSentinel explicitLast{
            population.data() + population.size(), &explicitComparisons};
        RandX::Xoshiro256StarStar engine(RandXTest::TestConstants::kDefaultEngineTestSeed);
        const auto explicitSample = RandX::RandSample(engine, first, explicitLast, sampleCount);
        REQUIRE(explicitSample.size() == static_cast<std::size_t>(sampleCount));
        CHECK(explicitComparisons == population.size() + 1);
        for (const int value : explicitSample)
            CHECK(std::find(population.begin(), population.end(), value) != population.end());

    }
    TEST_CASE("RandSample 实际实例化只移动 istream_view 三种入口")
    {
        using View = std::ranges::istream_view<int>;
        using Iterator = std::ranges::iterator_t<View>;
        static_assert(std::input_iterator<Iterator>);
        static_assert(!std::copy_constructible<Iterator>);
        static_assert(std::move_constructible<Iterator>);

        constexpr std::ptrdiff_t sampleCount = 2;
        const auto checkMembership = [sampleCount](const std::vector<int>& sample, const std::array<int, 4>& source) {
            REQUIRE(sample.size() == static_cast<std::size_t>(sampleCount));
            for (const int value : sample)
                CHECK(std::find(source.begin(), source.end(), value) != source.end());
        };
        const std::array<int, 4> source{13, 19, 29, 31};

        std::istringstream defaultInput("13 19 29 31");
        auto defaultView = std::views::istream<int>(defaultInput);
        auto defaultFirst = defaultView.begin();
        const auto defaultSample = RandX::RandSample(
            std::move(defaultFirst), std::default_sentinel, sampleCount);
        checkMembership(defaultSample, source);
        CHECK(defaultInput.eof());

        std::istringstream explicitInput("13 19 29 31");
        auto explicitView = std::views::istream<int>(explicitInput);
        auto explicitFirst = explicitView.begin();
        RandX::Xoshiro256StarStar engine(RandXTest::TestConstants::kDefaultEngineTestSeed);
        const auto explicitSample = RandX::RandSample(
            engine, std::move(explicitFirst), std::default_sentinel, sampleCount);
        checkMembership(explicitSample, source);
        CHECK(explicitInput.eof());

        std::istringstream rangesInput("13 19 29 31");
        auto rangesView = std::views::istream<int>(rangesInput);
        const auto rangesSample = RandX::ranges::RandSample(rangesView, sampleCount);
        checkMembership(rangesSample, source);
        CHECK(rangesInput.eof());

    }
    TEST_CASE("RandSample istream_view 零量与输入耗尽保持进度契约")
    {
        std::istringstream zeroInput("41 43");
        auto zeroView = std::views::istream<int>(zeroInput);
        const auto zeroSample = RandX::ranges::RandSample(zeroView, std::ptrdiff_t{0});
        CHECK(zeroSample.empty());
        int nextValue = 0;
        zeroInput >> nextValue;
        CHECK(nextValue == 43);

        std::istringstream shortInput("47 53");
        auto shortView = std::views::istream<int>(shortInput);
        RandX::Reseed(RandXTest::TestConstants::kDefaultEngineTestSeed);
        const auto initialDefaultState = RandX::DefaultEngine();
        const auto exhaustedSample = RandX::ranges::RandSample(shortView, std::ptrdiff_t{5});
        CHECK((exhaustedSample == std::vector<int>{47, 53}));
        CHECK(RandX::DefaultEngine() == initialDefaultState);

    }
}

#endif
