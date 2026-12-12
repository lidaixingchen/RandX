	namespace detail
	{
		template <class Engine>
		inline constexpr bool IsPortableSamplingEngine = []
		{
			using Source = std::remove_reference_t<Engine>;
			if constexpr (is_random_engine_v<Source>)
				return (Source::min)() == 0 &&
					((Source::max)() == (std::numeric_limits<std::uint32_t>::max)() ||
					 (Source::max)() == (std::numeric_limits<std::uint64_t>::max)());
			else
				return false;
		}();

		template <class T>
		inline constexpr bool IsPortableInteger = std::is_integral_v<T> &&
			!std::is_same_v<std::remove_cv_t<T>, bool> &&
			std::numeric_limits<T>::digits + std::is_signed_v<T> <=
				std::numeric_limits<std::uint64_t>::digits;

		template <class Engine>
		std::uint64_t PortableIndex(Engine& engine, std::uint64_t upper)
		{
			if (upper == 0)
				return 0;
			const std::uint64_t width = upper + 1;
			if (width == 0)
				return Generate64Bits(engine);

			// 舍去低端不足一个完整余数周期的值。
			const auto threshold = (std::uint64_t{0} - width) % width;
			std::uint64_t word;
			do
				word = Generate64Bits(engine);
			while (word < threshold);
			return word % width;
		}

		template <class T, class Engine>
		T PortableInteger(Engine& engine, T min, T max)
		{
			if (min > max)
				throw std::invalid_argument("portable::RandInt: min > max");
			const auto lo = static_cast<std::uint64_t>(min);
			const auto offset = PortableIndex(engine, static_cast<std::uint64_t>(max) - lo);

			if constexpr (std::is_signed_v<T>)
			{
				if (min < 0)
				{
					// 在零点拆开映射，保证转换到有符号类型的值可表示。
					const auto distanceToZero = std::uint64_t{0} - lo;
					if (offset >= distanceToZero)
						return static_cast<T>(offset - distanceToZero);
				}
				return static_cast<T>(min + static_cast<T>(offset));
			}
			else
				return static_cast<T>(lo + offset);
		}

		template <class Engine, class Iterator, class Diff, class Swap>
		void PortableShuffle(Engine& engine, Iterator first, Diff size, Swap swap)
		{
			for (auto remaining = size; remaining > 1; --remaining)
			{
				const auto tail = remaining - 1;
				const auto selected = PortableIndex(engine, static_cast<std::uint64_t>(tail));
				swap(first + tail, first + static_cast<Diff>(selected));
			}
		}
	}
