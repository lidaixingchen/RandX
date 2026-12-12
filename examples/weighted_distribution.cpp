#if defined(RANDX_EXAMPLE_CPP17)
#include "RandX_Cpp17.hpp"
#else
#include "RandX.hpp"
#endif

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>

int main()
{
    constexpr std::array weights{1, 0, 4, 2};
    constexpr std::uint64_t seed = 0x8C3C010CB4754C91ULL;
    constexpr std::size_t drawCount = 12;
    RandX::WeightedIndexDistribution distribution(weights);
    RandX::Xoshiro256StarStar engine(seed);

    std::array<std::size_t, weights.size()> counts{};
    for (std::size_t draw = 0; draw < drawCount; ++draw)
    {
        ++counts[distribution(engine)];
    }

    for (std::size_t index = 0; index < counts.size(); ++index)
    {
        std::cout << "下标 " << index << "，权重 " << weights[index]
                  << "，抽中次数 " << counts[index] << '\n';
    }
}
