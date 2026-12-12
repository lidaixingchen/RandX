	////////////////////////////////////////////////////////////////
	//
	//	SplitMix64
	//
// @randx-include ../common/engines/splitmix64.inc

	template <class SeedSeq,
		std::enable_if_t<detail::is_seed_sequence_v<SeedSeq>
			&& !std::is_same_v<std::decay_t<SeedSeq>, typename SplitMix64::state_type>
			&& !std::is_same_v<std::decay_t<SeedSeq>, SplitMix64>>*>
	inline constexpr SplitMix64::SplitMix64(SeedSeq& seq)
// @randx-include ../common/engines/splitmix64_seed_seq_constructor_body.inc

// @randx-include ../common/engines/splitmix64_shared_tail.inc

	////////////////////////////////////////////////////////////////
	//
	//	xoshiro256**
	//
// @randx-include ../common/engines/xoshiro256_star_star_next_definition.inc

// @randx-include ../common/engines/jump_method_definitions.inc

	////////////////////////////////////////////////////////////////
	//
	//	xoroshiro128**
	//
// @randx-include ../common/engines/xoroshiro128_star_star_next_definition.inc

// @randx-include ../common/engines/xoroshiro128_jump_definitions.inc

	////////////////////////////////////////////////////////////////
	//
	//	xoshiro128**
	//
// @randx-include ../common/engines/xoshiro128_star_star_next_definition.inc

// @randx-include ../common/engines/xoshiro128_jump_definitions.inc

	////////////////////////////////////////////////////////////////
	//
	//	xoroshiro64**
	//
// @randx-include ../common/engines/xoroshiro64_star_star_next_definition.inc

	////////////////////////////////////////////////////////////////
	//
	//	SFC64 (Small Fast Counter)
	//
// @randx-include ../common/engines/sfc64_sfc64_definition.inc

	template <class SeedSeq,
		std::enable_if_t<detail::is_seed_sequence_v<SeedSeq>
			&& !std::is_same_v<std::decay_t<SeedSeq>, typename SFC64::state_type>
			&& !std::is_same_v<std::decay_t<SeedSeq>, SFC64>>*>
	inline constexpr SFC64::SFC64(SeedSeq& seq)
		: Base()
// @randx-include ../common/engines/sfc64_seed_seq_constructor_body.inc

// @randx-include ../common/engines/sfc64_next_definition.inc

	////////////////////////////////////////////////////////////////
	//
	//	RomuDuoJr
	//
// @randx-include ../common/engines/romu_duo_jr_next_definition.inc

// @randx-include engines/stream_traits.inc

// @randx-include convenience/traits.inc

// @randx-include engines/streams.inc
