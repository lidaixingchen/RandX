	////////////////////////////////////////////////////////////////
	//
	//	多流接口（并行计算）
	//

	// 从同一种子定位流起点：内置引擎先执行高 32 位的 longJump，再执行低 32 位的 jump。
	// 流的使用预算由所选引擎的 jump 距离决定，参见 API 文档的多流契约。
	// 注意：Xoroshiro64 系列无 jump 函数，不支持多流
	namespace detail
	{
		template <class Engine, class = void>
		struct HasJump : std::false_type {};
		template <class Engine>
		struct HasJump<Engine, std::void_t<decltype(std::declval<Engine&>().jump())>>
			: std::is_same<void, decltype(std::declval<Engine&>().jump())> {};

		template <class Engine, class = void>
		struct HasStreamSeedConstructor : std::false_type {};
		template <class Engine>
		struct HasStreamSeedConstructor<Engine,
			std::void_t<decltype(Engine{ std::declval<std::uint64_t&>() })>> : std::true_type {};

		template <class Engine>
		struct HasStreamReturnConstruction : std::bool_constant<
			std::is_constructible<Engine, Engine&&>::value
				|| std::is_constructible<Engine, Engine&>::value> {};

		template <class Engine>
		struct HasStreamEngine : std::bool_constant<
			HasJump<Engine>::value
				&& HasStreamSeedConstructor<Engine>::value
				&& HasStreamReturnConstruction<Engine>::value> {};

		template <class Engine, class = void>
		struct HasLongJump : std::false_type {};
		template <class Engine>
		struct HasLongJump<Engine, std::void_t<decltype(std::declval<Engine&>().longJump())>> : std::true_type {};
	}

// @randx-include ../../common/engines/stream_jump_powers.inc

// @randx-include ../../common/engines/stream_jump_apply.inc
