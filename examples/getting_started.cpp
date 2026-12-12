#if defined(RANDX_EXAMPLE_CPP17)
#include <RandX_Cpp17.hpp>
#else
#include <RandX.hpp>
#endif

#include <cstdint>
#include <cstdlib>
#include <iostream>

int main()
{
    constexpr std::uint64_t Seed = 42;
    constexpr int FirstFace = 1;
    constexpr int LastFace = 6;

    RandX::Xoshiro256StarStar engine{Seed};
    const auto start = engine.serialize();
    const int face = RandX::RandInt(engine, FirstFace, LastFace);
    engine.deserialize(start);
    const int replay = RandX::RandInt(engine, FirstFace, LastFace);
    std::cout << face << '\n';
    return face == replay && FirstFace <= face && face <= LastFace ? EXIT_SUCCESS : EXIT_FAILURE;
}
