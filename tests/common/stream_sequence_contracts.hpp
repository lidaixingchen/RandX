#ifndef RANDX_TESTS_COMMON_STREAM_SEQUENCE_CONTRACTS_HPP
#define RANDX_TESTS_COMMON_STREAM_SEQUENCE_CONTRACTS_HPP

#include <cstdint>
#include <limits>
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

    template <class Engine>
    constexpr bool MatchesDefaultStreams()
    {
        RandX::StreamSequence<Engine> sequence;
        auto expectedFirst = RandX::MakeStreamEngine<Engine>(0);
        auto expectedSecond = RandX::MakeStreamEngine<Engine>(1);
        return !sequence.exhausted()
            && sequence.next()() == expectedFirst()
            && sequence.next()() == expectedSecond()
            && !sequence.exhausted();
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
            auto stream = sequence.next();
            CheckStream(stream, id);
        }
        CHECK_FALSE(sequence.exhausted());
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

        Sequence sequence(kSeed, kMaximumId - 1);
        CHECK_FALSE(sequence.exhausted());
        auto previous = sequence.next();
        CheckStream(previous, kMaximumId - 1);
        CHECK_FALSE(sequence.exhausted());
        auto last = sequence.next();
        CHECK(sequence.exhausted());
        CheckStream(last, kMaximumId);
        CHECK_THROWS_AS((void)sequence.next(), std::overflow_error);
        CHECK_THROWS_AS((void)sequence.next(), std::overflow_error);
        CHECK(sequence.exhausted());

        Sequence finalStream(kSeed, kMaximumId);
        CHECK_FALSE(finalStream.exhausted());
        auto direct = finalStream.next();
        CheckStream(direct, kMaximumId);
        CHECK(finalStream.exhausted());
    }
}

#endif
