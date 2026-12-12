	template <class Engine, std::enable_if_t<detail::HasStreamEngine<Engine>::value>* = nullptr>
	[[nodiscard]]
	inline constexpr Engine MakeStreamEngine(std::uint64_t streamId, std::uint64_t seed = DefaultSeed)
	{
		return detail::MakeStreamEngineWithId<Engine>(streamId, seed);
	}

	/// @brief 从指定编号起依次返回独立的内置引擎流。
	template <class Engine, std::enable_if_t<detail::StreamJumpPowerTable<Engine>::enabled>* = nullptr>
	// @randx-include ../../common/engines/stream_sequence.inc
