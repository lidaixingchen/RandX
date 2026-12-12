#ifndef RANDX_TESTS_COMMON_STREAM_SEQUENCE_CONTRACTS_HPP
#define RANDX_TESTS_COMMON_STREAM_SEQUENCE_CONTRACTS_HPP

#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include "doctest.h"

namespace RandXTest::StreamSequenceContracts
{
    inline constexpr std::uint64_t kSeed = 0x4D595DF4D0F33173ULL;
    inline constexpr std::uint64_t kSegmentSize =
        std::uint64_t{1} << std::numeric_limits<std::uint32_t>::digits;
    inline constexpr std::uint64_t kBoundarySegment = 3;
    inline constexpr std::uint64_t kSegmentBoundary = kSegmentSize * kBoundarySegment;
    inline constexpr std::uint64_t kAdjacentStreams = 2;
    inline constexpr std::uint64_t kMaximumId = (std::numeric_limits<std::uint64_t>::max)();
    inline constexpr int kOutputsPerStream = 8;

    template <class Engine, class = void>
    struct SupportsStreamSequence : std::false_type {};

    template <class Engine>
    struct SupportsStreamSequence<Engine, std::void_t<RandX::StreamSequence<Engine>>> : std::true_type {};

    struct CustomJumpEngine : RandX::Xoshiro256StarStar
    {
        using Xoshiro256StarStar::Xoshiro256StarStar;
    };

    static_assert(!SupportsStreamSequence<CustomJumpEngine>::value);
    static_assert(!SupportsStreamSequence<RandX::SFC64>::value);
    static_assert(!SupportsStreamSequence<RandX::Xoroshiro64StarStar>::value);

    template <class Engine, class = void>
    struct CanLocateStream : std::false_type {};

    template <class Engine>
    struct CanLocateStream<Engine, std::void_t<decltype(
        RandX::MakeStreamEngine<Engine>(std::uint64_t{}, std::uint64_t{}))>> : std::true_type {};

    struct LvalueSeedEngine
    {
        explicit constexpr LvalueSeedEngine(std::uint64_t& seed) noexcept : state(seed) {}

        constexpr void jump() noexcept { ++state; }

        std::uint64_t state;
    };

    struct RvalueSeedEngine
    {
        explicit RvalueSeedEngine(std::uint64_t&&) noexcept {}

        void jump() noexcept {}
    };

    template <class Engine>
    constexpr bool MatchesDefaultStreams()
    {
        RandX::StreamSequence<Engine> sequence;
        auto expectedFirst = RandX::MakeStreamEngine<Engine>(0);
        auto expectedSecond = RandX::MakeStreamEngine<Engine>(1);
        return sequence.next_id() == std::uint64_t{0}
            && sequence.next()() == expectedFirst()
            && sequence.next_id() == std::uint64_t{1}
            && sequence.next()() == expectedSecond()
            && sequence.next_id() == std::uint64_t{2};
    }

    static_assert(MatchesDefaultStreams<RandX::Xoshiro256StarStar>());
    static_assert(MatchesDefaultStreams<RandX::Xoroshiro128StarStar>());
    static_assert(MatchesDefaultStreams<RandX::Xoshiro128StarStar>());

    template <class Engine>
    void CheckStream(Engine& stream, std::uint64_t id)
    {
        auto expected = RandX::MakeStreamEngine<Engine>(id, kSeed);
        CHECK(stream.serialize() == expected.serialize());
        for (int output = 0; output < kOutputsPerStream; ++output)
        {
            const auto actualOutput = stream();
            CHECK(actualOutput == expected());
        }
        CHECK(stream.serialize() == expected.serialize());
    }
}

TEST_SUITE("公共/基础/引擎")
{
    TEST_CASE("MakeStreamEngine 使用具名种子构造自定义引擎")
    {
        using namespace RandXTest::StreamSequenceContracts;
        static_assert(CanLocateStream<LvalueSeedEngine>::value);
        static_assert(!CanLocateStream<RvalueSeedEngine>::value);

        constexpr std::uint64_t kSingleJumpId = 1;
        const auto stream = RandX::MakeStreamEngine<LvalueSeedEngine>(kSingleJumpId, kSeed);
        CHECK(stream.state == kSeed + kSingleJumpId);
    }

    TEST_CASE_TEMPLATE("StreamSequence 跨分段保持流起点与后续输出", Engine,
        RandX::Xoshiro256StarStar, RandX::Xoroshiro128StarStar, RandX::Xoshiro128StarStar)
    {
        using namespace RandXTest::StreamSequenceContracts;
        constexpr auto firstId = kSegmentBoundary - kAdjacentStreams;
        constexpr auto lastId = kSegmentBoundary + kAdjacentStreams;
        RandX::StreamSequence<Engine> sequence(kSeed, firstId);

        for (auto id = firstId; id <= lastId; ++id)
        {
            CAPTURE(id);
            const auto nextId = std::as_const(sequence).next_id();
            CHECK(nextId == id);
            CHECK(sequence.next_id() == nextId);
            auto stream = sequence.next();
            CheckStream(stream, id);
        }
        CHECK(sequence.next_id() == lastId + 1);
        CHECK_FALSE(sequence.exhausted());
    }

    TEST_CASE_TEMPLATE("StreamSequence 在分段进位前复制分配进度", Engine,
        RandX::Xoshiro256StarStar, RandX::Xoroshiro128StarStar, RandX::Xoshiro128StarStar)
    {
        using namespace RandXTest::StreamSequenceContracts;
        constexpr auto firstId = kSegmentBoundary - kAdjacentStreams;
        constexpr auto lastBeforeBoundary = kSegmentBoundary - 1;
        RandX::StreamSequence<Engine> sequence(kSeed, firstId);
        auto initial = sequence.next();
        CheckStream(initial, firstId);
        auto copy = sequence;

        auto last = sequence.next();
        CheckStream(last, lastBeforeBoundary);
        CHECK(sequence.next_id() == kSegmentBoundary);
        CHECK(copy.next_id() == lastBeforeBoundary);
        auto firstAfter = sequence.next();
        CheckStream(firstAfter, kSegmentBoundary);

        auto copyLast = copy.next();
        CheckStream(copyLast, lastBeforeBoundary);
        auto copyFirstAfter = copy.next();
        CheckStream(copyFirstAfter, kSegmentBoundary);
        CHECK(copy.next_id() == sequence.next_id());
    }

    TEST_CASE_TEMPLATE("StreamSequence 以种子和编号恢复分配进度", Engine,
        RandX::Xoshiro256StarStar, RandX::Xoroshiro128StarStar, RandX::Xoshiro128StarStar)
    {
        using namespace RandXTest::StreamSequenceContracts;
        constexpr auto firstId = kSegmentBoundary - kAdjacentStreams;
        RandX::StreamSequence<Engine> sequence(kSeed, firstId);
        auto allocated = sequence.next();
        CheckStream(allocated, firstId);

        const auto checkpoint = sequence.next_id();
        REQUIRE(checkpoint.has_value());
        REQUIRE(*checkpoint == firstId + 1);
        RandX::StreamSequence<Engine> restored(kSeed, *checkpoint);
        for (auto id = *checkpoint; id <= kSegmentBoundary; ++id)
        {
            CHECK(restored.next_id() == id);
            CHECK(restored.next_id() == sequence.next_id());
            auto original = sequence.next();
            auto resumed = restored.next();
            CHECK(original.serialize() == resumed.serialize());
            CheckStream(resumed, id);
        }
    }

    TEST_CASE_TEMPLATE("StreamSequence 返回独立的引擎", Engine,
        RandX::Xoshiro256StarStar, RandX::Xoroshiro128StarStar, RandX::Xoshiro128StarStar)
    {
        using namespace RandXTest::StreamSequenceContracts;
        RandX::StreamSequence<Engine> sequence(kSeed);
        auto first = sequence.next();
        auto second = sequence.next();
        auto expectedFirst = RandX::MakeStreamEngine<Engine>(0, kSeed);
        auto expectedSecond = RandX::MakeStreamEngine<Engine>(1, kSeed);

        for (int output = 0; output < kOutputsPerStream; ++output)
        {
            const auto firstOutput = first();
            CHECK(firstOutput == expectedFirst());
            CHECK(second.serialize() == expectedSecond.serialize());
        }
        CheckStream(second, 1);
        CHECK(first.serialize() == expectedFirst.serialize());

        auto third = sequence.next();
        CheckStream(third, 2);
    }

    TEST_CASE_TEMPLATE("StreamSequence 交付最大编号后耗尽", Engine,
        RandX::Xoshiro256StarStar, RandX::Xoroshiro128StarStar, RandX::Xoshiro128StarStar)
    {
        using namespace RandXTest::StreamSequenceContracts;
        using Sequence = RandX::StreamSequence<Engine>;
        static_assert(noexcept(std::declval<const Sequence&>().exhausted()));
        static_assert(noexcept(std::declval<const Sequence&>().next_id()));
        static_assert(std::is_same_v<decltype(std::declval<const Sequence&>().next_id()),
            std::optional<std::uint64_t>>);

        Sequence sequence(kSeed, kMaximumId - 1);
        CHECK_FALSE(sequence.exhausted());
        CHECK(sequence.next_id() == kMaximumId - 1);
        auto previous = sequence.next();
        CheckStream(previous, kMaximumId - 1);
        CHECK_FALSE(sequence.exhausted());
        const auto finalId = sequence.next_id();
        REQUIRE(finalId.has_value());
        REQUIRE(*finalId == kMaximumId);
        auto last = sequence.next();
        CHECK(sequence.exhausted());
        CHECK_FALSE(sequence.next_id().has_value());
        CheckStream(last, kMaximumId);
        CHECK_THROWS_AS((void)sequence.next(), std::overflow_error);
        CHECK_THROWS_AS((void)sequence.next(), std::overflow_error);
        CHECK(sequence.exhausted());

        Sequence finalStream(kSeed, *finalId);
        CHECK_FALSE(finalStream.exhausted());
        auto direct = finalStream.next();
        CheckStream(direct, kMaximumId);
        CHECK(finalStream.exhausted());
        CHECK_FALSE(finalStream.next_id().has_value());
    }
}

#endif
