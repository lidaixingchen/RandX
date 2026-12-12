#if defined(RANDX_EXAMPLE_CPP17)
#include "RandX_Cpp17.hpp"
#else
#include "RandX.hpp"
#endif

#include <array>
#include <cstdint>
#include <iostream>

int main()
{
    using Engine = RandX::Xoshiro256StarStar;
    constexpr std::uint64_t kFirstTaskId = 0;
    constexpr std::array kTasks{"需求模拟", "配送模拟", "库存模拟"};

    RandX::StreamSequence<Engine> sequence(RandX::DefaultSeed, kFirstTaskId);
    for (const auto* task : kTasks)
    {
        auto taskEngine = sequence.next();
        std::cout << task << ' ' << taskEngine() << '\n';
    }
}
