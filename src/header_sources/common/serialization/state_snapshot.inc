	namespace detail
	{
		struct StateSnapshotDescriptor
		{
			std::string_view engine_name;
			std::string_view layout_version;
		};

		inline constexpr std::string_view StateSnapshotTag = "RandX";
		inline constexpr std::string_view StateSnapshotFormatVersion = "1";
		inline constexpr std::string_view StateSnapshotLayoutV1 = "1";
		inline constexpr std::string_view StateSnapshotWhitespace = " \t\n\r\f\v";
		inline constexpr char StateSnapshotSeparator = ' ';

		template <class Engine>
		inline constexpr StateSnapshotDescriptor StateSnapshotDescriptorFor{};

		template <>
		inline constexpr StateSnapshotDescriptor StateSnapshotDescriptorFor<SplitMix64>{
			"SplitMix64", StateSnapshotLayoutV1 };
		template <>
		inline constexpr StateSnapshotDescriptor StateSnapshotDescriptorFor<Xoshiro256StarStar>{
			"Xoshiro256StarStar", StateSnapshotLayoutV1 };
		template <>
		inline constexpr StateSnapshotDescriptor StateSnapshotDescriptorFor<Xoroshiro128StarStar>{
			"Xoroshiro128StarStar", StateSnapshotLayoutV1 };
		template <>
		inline constexpr StateSnapshotDescriptor StateSnapshotDescriptorFor<Xoshiro128StarStar>{
			"Xoshiro128StarStar", StateSnapshotLayoutV1 };
		template <>
		inline constexpr StateSnapshotDescriptor StateSnapshotDescriptorFor<Xoroshiro64StarStar>{
			"Xoroshiro64StarStar", StateSnapshotLayoutV1 };
		template <>
		inline constexpr StateSnapshotDescriptor StateSnapshotDescriptorFor<SFC64>{
			"SFC64", StateSnapshotLayoutV1 };
		template <>
		inline constexpr StateSnapshotDescriptor StateSnapshotDescriptorFor<RomuDuoJr>{
			"RomuDuoJr", StateSnapshotLayoutV1 };

		inline std::string_view ReadStateSnapshotToken(std::string_view& input) noexcept
		{
			const auto start = input.find_first_not_of(StateSnapshotWhitespace);
			if (start == std::string_view::npos)
			{
				input = {};
				return {};
			}
			input.remove_prefix(start);
			const auto end = input.find_first_of(StateSnapshotWhitespace);
			const auto token = input.substr(0, end);
			input.remove_prefix(token.size());
			return token;
		}

		template <class Word>
		inline void AppendStateSnapshotWord(std::string& output, Word word)
		{
			char digits[std::numeric_limits<Word>::digits10 + 1];
			const auto result = std::to_chars(digits, digits + sizeof(digits), word);
			output += StateSnapshotSeparator;
			output.append(digits, result.ptr);
		}

		template <class Word>
		inline void ReadStateSnapshotWord(std::string_view& input, Word& word)
		{
			const auto token = ReadStateSnapshotToken(input);
			if (token.empty())
				throw std::invalid_argument("Missing RandX state snapshot word");

			const auto end = token.data() + token.size();
			const auto result = std::from_chars(token.data(), end, word);
			if (result.ec != std::errc{} || result.ptr != end)
				throw std::invalid_argument("Invalid RandX state snapshot word");
		}
	}

	/// @brief 将内置伪随机引擎的当前状态编码为可持久化文本。
	template <class Engine,
		std::enable_if_t<!detail::StateSnapshotDescriptorFor<Engine>.engine_name.empty(), int> = 0>
	[[nodiscard]]
	inline std::string SaveState(const Engine& engine)
	{
		const auto descriptor = detail::StateSnapshotDescriptorFor<Engine>;
		std::string output(detail::StateSnapshotTag);
		output += detail::StateSnapshotSeparator;
		output += detail::StateSnapshotFormatVersion;
		output += detail::StateSnapshotSeparator;
		output += descriptor.engine_name;
		output += detail::StateSnapshotSeparator;
		output += descriptor.layout_version;

		const auto state = engine.serialize();
		if constexpr (std::is_integral_v<typename Engine::state_type>)
			detail::AppendStateSnapshotWord(output, state);
		else
			for (const auto word : state)
				detail::AppendStateSnapshotWord(output, word);
		return output;
	}

	/// @brief 恢复同类型引擎；快照无效时抛出 std::invalid_argument，保留原状态。
	template <class Engine,
		std::enable_if_t<!detail::StateSnapshotDescriptorFor<Engine>.engine_name.empty(), int> = 0>
	inline void RestoreState(Engine& engine, std::string_view input)
	{
		const auto descriptor = detail::StateSnapshotDescriptorFor<Engine>;
		if (detail::ReadStateSnapshotToken(input) != detail::StateSnapshotTag
			|| detail::ReadStateSnapshotToken(input) != detail::StateSnapshotFormatVersion
			|| detail::ReadStateSnapshotToken(input) != descriptor.engine_name
			|| detail::ReadStateSnapshotToken(input) != descriptor.layout_version)
			throw std::invalid_argument("Invalid RandX state snapshot header");

		typename Engine::state_type state{};
		if constexpr (std::is_integral_v<typename Engine::state_type>)
			detail::ReadStateSnapshotWord(input, state);
		else
			for (auto& word : state)
				detail::ReadStateSnapshotWord(input, word);

		if (!detail::ReadStateSnapshotToken(input).empty() || !EngineStateTraits<Engine>::IsValid(state))
			throw std::invalid_argument("Invalid RandX state snapshot");
		engine.deserialize(state);
	}
