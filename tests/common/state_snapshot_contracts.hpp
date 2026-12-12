#ifndef RANDX_TESTS_COMMON_STATE_SNAPSHOT_CONTRACTS_HPP
#define RANDX_TESTS_COMMON_STATE_SNAPSHOT_CONTRACTS_HPP

#include <array>
#include <cstdint>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include "doctest.h"

namespace RandXTest::StateSnapshot
{
	struct CounterEngine
	{
		using state_type = std::array<std::uint64_t, 2>;

		state_type state{};

		state_type serialize() const noexcept { return state; }
		void deserialize(const state_type& value) noexcept { state = value; }
		std::uint64_t operator()() noexcept { return state.front()++; }
	};

	struct BoundedCounterEngine
	{
		using state_type = CounterEngine::state_type;
		mutable state_type state{};

		state_type serialize() const noexcept { return state; }
		void deserialize(const state_type& value) const noexcept { state = value; }
	};
	struct DerivedSplitMix64 : RandX::SplitMix64 {};
}

template <>
struct RandX::EngineStateTraits<RandXTest::StateSnapshot::BoundedCounterEngine>
{
	static constexpr bool IsValid(const RandXTest::StateSnapshot::BoundedCounterEngine::state_type& state) noexcept
	{
		return state.front() != 0 && state.back() <= state.front();
	}
};

namespace RandXTest::StateSnapshot
{
	template <class Engine, class = void>
	struct CanSaveState : std::false_type {};

	template <class Engine>
	struct CanSaveState<Engine, std::void_t<decltype(RandX::SaveState(std::declval<const Engine&>()))>>
		: std::is_same<decltype(RandX::SaveState(std::declval<const Engine&>())), std::string> {};

	template <class Engine, class = void>
	struct CanRestoreState : std::false_type {};

	template <class Engine>
	struct CanRestoreState<Engine, std::void_t<decltype(RandX::RestoreState(
		std::declval<Engine&>(), std::declval<std::string_view>()))>>
		: std::is_same<decltype(RandX::RestoreState(
			std::declval<Engine&>(), std::declval<std::string_view>())), void> {};

	template <class Engine>
	void CheckSnapshotRoundTrip(Engine original, std::string_view expectedText)
	{
		static_assert(CanSaveState<Engine>::value);
		static_assert(CanRestoreState<Engine>::value);

		constexpr std::uint64_t RestoreSeed = 12345;
		constexpr int SequenceLength = 16;
		const auto originalState = original.serialize();
		const auto text = RandX::SaveState(original);
		CHECK(text == expectedText);
		CHECK(original.serialize() == originalState);

		Engine restored{ RestoreSeed };
		RandX::RestoreState(restored, expectedText);
		CHECK(restored.serialize() == originalState);
		for (int i = 0; i < SequenceLength; ++i)
			CHECK(restored() == original());
		CHECK(restored.serialize() == original.serialize());
	}

	template <class Engine>
	void CheckRejectedSnapshot(Engine& engine, std::string_view text)
	{
		CAPTURE(text);
		const auto state = engine.serialize();
		CHECK_THROWS_AS(RandX::RestoreState(engine, text), std::invalid_argument);
		CHECK(engine.serialize() == state);
	}

	class SnapshotPunctuation : public std::numpunct<char>
	{
		char do_thousands_sep() const override { return ':'; }
		std::string do_grouping() const override { return "\3"; }
	};

	class SnapshotLocaleGuard
	{
	public:
		SnapshotLocaleGuard()
			: previous_(std::locale::global(std::locale(std::locale::classic(), new SnapshotPunctuation)))
		{
		}

		~SnapshotLocaleGuard() { std::locale::global(previous_); }

	private:
		std::locale previous_;
	};

	static_assert(!CanSaveState<RandX::ChaCha20>::value && !CanRestoreState<RandX::ChaCha20>::value);
	static_assert(!CanSaveState<CounterEngine>::value && !CanRestoreState<CounterEngine>::value);
	static_assert(!CanSaveState<DerivedSplitMix64>::value && !CanRestoreState<DerivedSplitMix64>::value);
	static_assert(!CanSaveState<int>::value && !CanRestoreState<int>::value);
	static_assert(CanSaveState<const RandX::SplitMix64>::value);
	static_assert(!CanRestoreState<const RandX::SplitMix64>::value);
}

TEST_SUITE("公共/基础/状态快照")
{
	TEST_CASE("自定义数组状态默认接受全零")
	{
		using RandXTest::StateSnapshot::CounterEngine;
		constexpr CounterEngine::state_type Zero{};
		constexpr CounterEngine::state_type Nonzero{ 17, 29 };
		static_assert(RandX::EngineStateTraits<CounterEngine>::IsValid(Zero));
		static_assert(RandX::EngineStateTraits<CounterEngine>::IsValid(Nonzero));

		for (const auto& state : { Zero, Nonzero })
		{
			CounterEngine original{ state };
			CounterEngine restored{ Nonzero };
			std::stringstream stream;
			RandX::operator<<(stream, original);
			if (state == Zero)
				CHECK(stream.str() == "0 0");
			RandX::operator>>(stream, restored);
			CHECK_FALSE(stream.fail());
			CHECK(restored.serialize() == state);
			CHECK(restored() == original());
		}
	}

	TEST_CASE("自定义状态验证规则控制流恢复")
	{
		using RandXTest::StateSnapshot::BoundedCounterEngine;
		constexpr BoundedCounterEngine::state_type Initial{ 17, 13 };
		constexpr BoundedCounterEngine::state_type Valid{ 13, 7 };
		const auto checkStream = [&](auto& engine)
		{
			for (const auto* invalidText : { "0 0", "13 17" })
			{
				std::istringstream stream(invalidText);
				RandX::operator>>(stream, engine);
				CHECK(stream.fail());
				CHECK(engine.serialize() == Initial);
			}

			std::istringstream stream("13 7");
			RandX::operator>>(stream, engine);
			CHECK_FALSE(stream.fail());
			CHECK(engine.serialize() == Valid);
		};

		BoundedCounterEngine engine{ Initial };
		const BoundedCounterEngine constant{ Initial };
		checkStream(engine);
		checkStream(constant);
	}

	TEST_CASE("七种内置引擎的快照文本和恢复序列固定")
	{
		using RandXTest::StateSnapshot::CheckSnapshotRoundTrip;
		using namespace RandX;
		constexpr std::uint32_t Max32 = (std::numeric_limits<std::uint32_t>::max)();
		constexpr std::uint64_t Max64 = (std::numeric_limits<std::uint64_t>::max)();
		constexpr SplitMix64::state_type Zero{};
		constexpr SFC64::state_type ZeroCounter{};
		constexpr Xoshiro256StarStar::state_type Xoshiro256State{ Max64, 2, 3, 4 };
		constexpr Xoroshiro128StarStar::state_type Xoroshiro128State{ 1, Max64 };
		constexpr Xoshiro128StarStar::state_type Xoshiro128State{ 1, 2, Max32, 4 };
		constexpr Xoroshiro64StarStar::state_type Xoroshiro64State{ Max32, 2 };
		constexpr RomuDuoJr::state_type RomuState{ 1, 2 };

		CheckSnapshotRoundTrip(SplitMix64{ Zero }, "RandX 1 SplitMix64 1 0");
		CheckSnapshotRoundTrip(SplitMix64{ Max64 }, "RandX 1 SplitMix64 1 18446744073709551615");
		CheckSnapshotRoundTrip(Xoshiro256StarStar{ Xoshiro256State },
			"RandX 1 Xoshiro256StarStar 1 18446744073709551615 2 3 4");
		CheckSnapshotRoundTrip(Xoroshiro128StarStar{ Xoroshiro128State },
			"RandX 1 Xoroshiro128StarStar 1 1 18446744073709551615");
		CheckSnapshotRoundTrip(Xoshiro128StarStar{ Xoshiro128State },
			"RandX 1 Xoshiro128StarStar 1 1 2 4294967295 4");
		CheckSnapshotRoundTrip(Xoroshiro64StarStar{ Xoroshiro64State },
			"RandX 1 Xoroshiro64StarStar 1 4294967295 2");
		CheckSnapshotRoundTrip(SFC64{ ZeroCounter }, "RandX 1 SFC64 1 0 0 0 0");
		CheckSnapshotRoundTrip(RomuDuoJr{ RomuState }, "RandX 1 RomuDuoJr 1 1 2");
	}

	TEST_CASE("无效快照保留完整原状态")
	{
		using RandXTest::StateSnapshot::CheckRejectedSnapshot;
		RandX::Xoroshiro64StarStar small;
		RandX::Xoroshiro128StarStar wide;
		constexpr std::string_view InvalidSmallSnapshots[]{
			"",
			"1 2",
			"RandY 1 Xoroshiro64StarStar 1 1 2",
			"RandX 2 Xoroshiro64StarStar 1 1 2",
			"RandX 1 Xoroshiro64StarStar 2 1 2",
			"RandX 1 Xoroshiro64StarStar 1",
			"RandX 1 Xoroshiro64StarStar 1 1",
			"RandX 1 Xoroshiro64StarStar 1 1 2 3",
			"RandX 1 Xoroshiro64StarStar 1 0 0",
			"RandX 1 Xoroshiro64StarStar 1 1 4294967296",
			"RandX 1 Xoroshiro64StarStar 1 1 -2",
			"RandX 1 Xoroshiro64StarStar 1 1 +2",
			"RandX 1 Xoroshiro64StarStar 1 1 0x2",
			"RandX 1 Xoroshiro64StarStar 1 1 2e0",
		};
		for (const auto text : InvalidSmallSnapshots)
			CheckRejectedSnapshot(small, text);

		auto embeddedNull = RandX::SaveState(small);
		embeddedNull.push_back('\0');
		CheckRejectedSnapshot(small, embeddedNull);

		CheckRejectedSnapshot(wide, "RandX 1 Xoroshiro128StarStar 1 1 18446744073709551616");
		CheckRejectedSnapshot(wide, RandX::SaveState(small));
		RandX::RomuDuoJr sameLayout;
		CheckRejectedSnapshot(wide, RandX::SaveState(sameLayout));

		RandX::Xoshiro256StarStar large;
		RandX::Xoshiro128StarStar compact;
		CheckRejectedSnapshot(large, "RandX 1 Xoshiro256StarStar 1 0 0 0 0");
		CheckRejectedSnapshot(compact, "RandX 1 Xoshiro128StarStar 1 0 0 0 0");
		CheckRejectedSnapshot(wide, "RandX 1 Xoroshiro128StarStar 1 0 0");
		CheckRejectedSnapshot(sameLayout, "RandX 1 RomuDuoJr 1 0 0");
	}

	TEST_CASE("快照使用十进制和 ASCII 空白")
	{
		const RandXTest::StateSnapshot::SnapshotLocaleGuard nonclassicLocale;
		constexpr RandX::SplitMix64::state_type KnownState = 1234567890;
		RandX::SplitMix64 engine;
		RandX::RestoreState(engine, " \tRandX\r\n1\tSplitMix64  1\f1234567890\v ");
		CHECK(engine.serialize() == KnownState);
		CHECK(RandX::SaveState(engine) == "RandX 1 SplitMix64 1 1234567890");
		RandXTest::StateSnapshot::CheckRejectedSnapshot(engine, "RandX 1 SplitMix64 1 1:234:567:890");
	}
}

#endif
