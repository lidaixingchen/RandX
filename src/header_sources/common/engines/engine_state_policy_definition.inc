	class Xoshiro256StarStar;
	class Xoroshiro128StarStar;
	class Xoshiro128StarStar;
	class Xoroshiro64StarStar;
	class RomuDuoJr;

	namespace detail
	{
		template <class Engine>
		struct EngineStatePolicy
		{
			static constexpr bool AllowsZeroState = true;
		};

		struct AbsorbingZeroStatePolicy
		{
			static constexpr bool AllowsZeroState = false;
		};

		template <>
		struct EngineStatePolicy<Xoshiro256StarStar> : AbsorbingZeroStatePolicy {};

		template <>
		struct EngineStatePolicy<Xoroshiro128StarStar> : AbsorbingZeroStatePolicy {};

		template <>
		struct EngineStatePolicy<Xoshiro128StarStar> : AbsorbingZeroStatePolicy {};

		template <>
		struct EngineStatePolicy<Xoroshiro64StarStar> : AbsorbingZeroStatePolicy {};

		template <>
		struct EngineStatePolicy<RomuDuoJr> : AbsorbingZeroStatePolicy {};
	}
