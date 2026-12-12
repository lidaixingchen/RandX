#ifndef RANDX_TESTS_COMMON_WEIGHTED_INDEX_DISTRIBUTION_CONTRACTS_HPP
#define RANDX_TESTS_COMMON_WEIGHTED_INDEX_DISTRIBUTION_CONTRACTS_HPP

#include <array>
#include <cstddef>
#include <limits>
#include <list>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include "doctest.h"
#include "fixtures.hpp"

namespace RandXTest::WeightedIndexFixtures
{
using Distribution = RandX::WeightedIndexDistribution;
using Engine = RandX::Xoshiro256StarStar;

inline constexpr auto Seed = TestConstants::kDefaultEngineTestSeed;
inline constexpr std::size_t DrawCount = 128;
inline constexpr std::array DenseWeights{1, 4, 2, 3};
inline constexpr std::array SingleActiveWeights{0, 0, 1};
inline constexpr auto SingleActiveIndex = SingleActiveWeights.size() - 1;

struct VoidEmptyWeights : std::array<int, DenseWeights.size()>
{
    void empty() const {}
};

struct WeightSentinel
{
    const int* last{};

    friend bool operator==(const int* it, WeightSentinel end) { return it == end.last; }
    friend bool operator==(WeightSentinel end, const int* it) { return it == end; }
    friend bool operator!=(const int* it, WeightSentinel end) { return !(it == end); }
    friend bool operator!=(WeightSentinel end, const int* it) { return !(end == it); }
};

struct AdlWeights
{
    using size_type = std::size_t;
    using value_type = int;
    std::array<int, DenseWeights.size()> values;

    bool empty() const { return values.empty(); }
    auto begin() { return values.begin(); }
    auto end() { return values.end(); }

    friend const int* begin(const AdlWeights& weights) { return weights.values.data(); }
    friend WeightSentinel end(const AdlWeights& weights)
    {
        return {weights.values.data() + weights.values.size()};
    }
};

struct MemberAndAdlWeights
{
    using size_type = std::size_t;
    using value_type = int;
    std::array<int, 2> members{0, 1};
    std::array<int, 2> external{1, 0};

    bool empty() const { return members.empty(); }
    auto begin() const { return members.begin(); }
    auto end() const { return members.end(); }

    friend auto begin(const MemberAndAdlWeights& weights) { return weights.external.begin(); }
    friend auto end(const MemberAndAdlWeights& weights) { return weights.external.end(); }
};

struct AdlRangeWithOtherMembers : AdlWeights
{
    void begin() const {}
    void end() const {}

    friend const int* begin(const AdlRangeWithOtherMembers& weights) { return weights.values.data(); }
    friend const int* end(const AdlRangeWithOtherMembers& weights)
    {
        return weights.values.data() + weights.values.size();
    }
};

struct LegacyWeights
{
    using size_type = std::size_t;
    using value_type = int;

    struct Iterator
    {
        const int* current;

        int operator*() const { return *current; }
        Iterator& operator++() { ++current; return *this; }
        friend bool operator!=(const Iterator& it, WeightSentinel end) { return it.current != end.last; }
    };

    std::array<int, DenseWeights.size()> values;

    bool empty() const { return values.empty(); }
    Iterator begin() const { return {values.data()}; }
    WeightSentinel end() const { return {values.data() + values.size()}; }
};
static_assert(std::is_constructible_v<Distribution, const AdlWeights&>);
static_assert(std::is_constructible_v<Distribution, const decltype(DenseWeights)&>);
static_assert(!std::is_constructible_v<Distribution, const VoidEmptyWeights&>);
static_assert(!std::is_convertible_v<decltype(DenseWeights), Distribution>);
static_assert(!std::is_constructible_v<Distribution, int>);
static_assert(!std::is_constructible_v<Distribution, const std::vector<bool>&>);
static_assert(!std::is_constructible_v<Distribution, const std::list<std::string>&>);
static_assert(std::is_invocable_r_v<std::size_t, Distribution&, std::mt19937&>);
static_assert(std::is_same_v<std::invoke_result_t<Distribution&, Engine&>, std::size_t>);
static_assert(!std::is_invocable_v<Distribution&, int&>);
static_assert(!std::is_invocable_v<Distribution&, Engine>);
static_assert(!std::is_invocable_v<const Distribution&, Engine&>);

template<class WeightContainer>
void CheckSequence(Distribution& distribution, const WeightContainer& weights)
{
    Engine reusableEngine{Seed};
    Engine containerEngine{Seed};
    for (std::size_t draw = 0; draw < DrawCount; ++draw)
    {
        CHECK(distribution(reusableEngine) == RandX::RandWeighted(containerEngine, weights));
    }
    CHECK(reusableEngine.serialize() == containerEngine.serialize());
}
}

TEST_SUITE("公共/基础/分布")
{
    using namespace RandXTest::WeightedIndexFixtures;

    TEST_CASE("WeightedIndexDistribution 校验权重且保留默认引擎状态")
    {
        constexpr auto maxWeight = (std::numeric_limits<double>::max)();
        constexpr auto minWeight = (std::numeric_limits<double>::min)();
        constexpr auto infinity = std::numeric_limits<double>::infinity();
        constexpr auto nan = std::numeric_limits<double>::quiet_NaN();
        constexpr std::array allZero{0, 0};
        constexpr std::array negative{1, -1};
        constexpr std::array infinite{1.0, infinity};
        constexpr std::array notANumber{1.0, nan};
        constexpr std::array underflow{maxWeight, minWeight};

        const auto defaultState = RandX::DefaultEngine().serialize();
        CHECK_THROWS_AS((void)Distribution(std::vector<int>{}), std::invalid_argument);
        CHECK_THROWS_AS((void)Distribution(allZero), std::invalid_argument);
        CHECK_THROWS_AS((void)Distribution(negative), std::invalid_argument);
        CHECK_THROWS_AS((void)Distribution(infinite), std::invalid_argument);
        CHECK_THROWS_AS((void)Distribution(notANumber), std::invalid_argument);
        CHECK_THROWS_AS((void)Distribution(underflow), std::range_error);
        CHECK(RandX::DefaultEngine().serialize() == defaultState);

        Distribution distribution(DenseWeights);
        CheckSequence(distribution, DenseWeights);
        CHECK(RandX::DefaultEngine().serialize() == defaultState);
    }

    TEST_CASE("WeightedIndexDistribution 通过常量 ADL 范围和独立哨兵保存权重")
    {
        const AdlWeights weights{DenseWeights};
        Distribution distribution(weights);
        CheckSequence(distribution, DenseWeights);
        CheckSequence(distribution, weights);
        const AdlRangeWithOtherMembers external{weights};
        Distribution fromExternal(external);
        CheckSequence(fromExternal, DenseWeights);
        CheckSequence(fromExternal, external);
    }

    TEST_CASE("权重接口优先使用可读的常量成员范围")
    {
        const MemberAndAdlWeights weights;
        constexpr std::size_t memberIndex = 1;
        Engine engine{Seed};
        Distribution distribution(weights);
        CHECK(distribution(engine) == memberIndex);
        CHECK(RandX::RandWeighted(engine, weights) == memberIndex);
        const auto selected = RandX::RandWeightedSampleIndices(engine, weights, 1);
        REQUIRE(selected.size() == 1);
        CHECK(selected.front() == memberIndex);
    }

    TEST_CASE("RandWeighted 支持自定义迭代器和独立哨兵")
    {
        const LegacyWeights weights{DenseWeights};
        Distribution distribution(DenseWeights);
        CheckSequence(distribution, weights);
    }
    TEST_CASE("WeightedIndexDistribution 保留源容器的权重与原下标")
    {
        auto distribution = []
        {
            std::list<int> weights(SingleActiveWeights.begin(), SingleActiveWeights.end());
            Distribution result(weights);
            weights.clear();
            weights.push_back(SingleActiveWeights.back());
            return result;
        }();

        Engine engine{Seed};
        CHECK(distribution(engine) == SingleActiveIndex);
        CheckSequence(distribution, SingleActiveWeights);
    }

    TEST_CASE("WeightedIndexDistribution 复制移动与权重替换")
    {
        Distribution original(DenseWeights);
        Distribution copy(original);
        Distribution moved(std::move(copy));
        copy = Distribution(SingleActiveWeights);
        CheckSequence(copy, SingleActiveWeights);

        Distribution assigned(SingleActiveWeights);
        assigned = original;
        copy = std::move(assigned);
        assigned = Distribution(SingleActiveWeights);
        original = Distribution(SingleActiveWeights);

        CHECK_THROWS_AS((void)(moved = Distribution(std::vector<int>{})), std::invalid_argument);
        CheckSequence(moved, DenseWeights);
        CheckSequence(copy, DenseWeights);
        CheckSequence(assigned, SingleActiveWeights);
        CheckSequence(original, SingleActiveWeights);
    }

    TEST_CASE("WeightedIndexDistribution 稀疏极端权重与容器序列等价")
    {
        constexpr auto maxWeight = (std::numeric_limits<double>::max)();
        constexpr auto minWeight = (std::numeric_limits<double>::min)();
        constexpr std::array largeWeights{0.0, maxWeight, 0.0, maxWeight / 2.0, 0.0};
        constexpr std::array smallWeights{0.0, minWeight, 0.0, minWeight / 2.0, 0.0};
        for (const auto& weights : {largeWeights, smallWeights})
        {
            Distribution distribution(weights);
            CheckSequence(distribution, weights);

            Engine engine{Seed};
            for (std::size_t draw = 0; draw < DrawCount; ++draw)
            {
                const auto index = distribution(engine);
                REQUIRE(index < weights.size());
                CHECK(weights[index] > 0.0);
            }
        }
    }
}

#endif
