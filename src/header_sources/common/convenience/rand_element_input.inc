	namespace detail
	{
		using RandElementCount = std::uint64_t;

		template <class Diff, class Engine>
		inline RandElementCount DrawRandElementIndex(Engine& engine, RandElementCount upper)
		{
			if constexpr (std::is_integral_v<Diff> &&
				std::numeric_limits<Diff>::digits <= std::numeric_limits<RandElementCount>::digits)
			{
				if (upper <= static_cast<RandElementCount>((std::numeric_limits<Diff>::max)()))
					return static_cast<RandElementCount>(RandInt<Diff>(engine, Diff{0}, static_cast<Diff>(upper)));
			}
			return RandInt<RandElementCount>(engine, RandElementCount{0}, upper);
		}

		template <class It, class Diff, class GetEngine>
		inline It RandElementRandomAccess(It first, Diff size, GetEngine&& getEngine)
		{
			if (size <= Diff{0})
				throw std::invalid_argument("RandElement: empty range");

			if constexpr (std::numeric_limits<Diff>::digits > std::numeric_limits<RandElementCount>::digits)
			{
				if (size > static_cast<Diff>((std::numeric_limits<RandElementCount>::max)()))
					throw std::length_error("RandElement: range exceeds count capacity");
			}
			const auto upper = static_cast<RandElementCount>(size) - 1;
			return first + static_cast<Diff>(DrawRandElementIndex<Diff>(getEngine(), upper));
		}

		template <class T, class Diff, class It, class Sentinel, class GetEngine>
		inline T
		RandElementInput(It& first, Sentinel& last, GetEngine&& getEngine)
		{
			constexpr auto maxCount = (std::numeric_limits<RandElementCount>::max)();

			if (first == last)
				throw std::invalid_argument("RandElement: empty range");
			T selected = *first;
			++first;
			RandElementCount count = 1;
			while (first != last)
			{
				if (count == maxCount)
					throw std::length_error("RandElement: range exceeds count capacity");

				if (DrawRandElementIndex<Diff>(getEngine(), count) == 0)
					selected = *first;
				++first;
				++count;
			}
			if constexpr (std::is_constructible_v<T, T&&>)
				return selected;
			else
				return static_cast<const T&>(selected);
		}
	}
