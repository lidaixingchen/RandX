#if defined(RANDX_EXAMPLE_CPP17)
# include "RandX_Cpp17.hpp"
#else
# include "RandX.hpp"
#endif

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <numeric>

int main()
{
	constexpr std::uint64_t seed = 42;
	constexpr int lower = -30;
	constexpr int upper = 27;
	constexpr std::size_t tileCount = 8;
	constexpr std::size_t populationSize = 1'000'000'000;
	constexpr std::size_t sampleCount = 5;
	RandX::SplitMix64 engine{seed};

	std::cout << "闭区间整数：" << RandX::portable::RandInt(engine, lower, upper) << '\n';
	std::array<int, tileCount> tiles{};
	std::iota(tiles.begin(), tiles.end(), 0);
	RandX::portable::RandShuffle(engine, tiles);
	std::cout << "洗牌结果：";
	for (auto tile : tiles)
		std::cout << ' ' << tile;

	std::cout << "\n抽中的索引：";
	for (auto index : RandX::portable::RandSampleIndices(engine, populationSize, sampleCount))
		std::cout << ' ' << index;
	std::cout << '\n';
}
