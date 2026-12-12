#if defined(RANDX_EXAMPLE_CPP17)
#include "RandX_Cpp17.hpp"
#else
#include "RandX.hpp"
#endif

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string_view>

int main()
{
    constexpr std::array<std::string_view, 4> candidates{"甲", "乙", "丙", "丁"};
    constexpr std::array weights{1, 0, 2, 7};
    constexpr std::size_t count = 2;
    constexpr std::uint64_t seed = 42;
    RandX::Xoshiro256StarStar engine{seed};

    const auto sample = RandX::RandWeightedSampleIndices(engine, weights, count);
    std::cout << "入选项";
    for (const std::size_t index : sample)
        std::cout << ' ' << candidates[index];
    std::cout << '\n';
}
