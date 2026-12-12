		template <class T>
		inline constexpr bool IsWeightedSampleWeight =
			std::is_arithmetic_v<T> && !std::is_same_v<std::remove_cv_t<T>, bool>;

		template <class Engine>
		inline double WeightedSampleOpenUnit(Engine& engine)
		{
			constexpr int gridBits = std::numeric_limits<double>::digits - 1;
			constexpr int wordBits = std::numeric_limits<std::uint64_t>::digits;
			constexpr auto gridCells = std::uint64_t{1} << gridBits;
			const auto cell = Generate64Bits(engine) >> (wordBits - gridBits);
			// 中点恰好可表示，避免在对数变换中取到 0 或 1。
			return (static_cast<double>(cell) + 0.5) / static_cast<double>(gridCells);
		}

		template <class Work>
		struct WeightedSampleEntry
		{
			Work key;
			std::size_t index;

			bool operator<(const WeightedSampleEntry& other) const noexcept
			{
				return key < other.key || (key == other.key && index < other.index);
			}
		};

		template <class Weight, class It, class Sentinel, class GetEngine>
		inline std::vector<std::size_t> WeightedSampleIndices(
			It first, const Sentinel& last, std::size_t count, GetEngine&& getEngine)
		{
			using Work = std::conditional_t<
				std::is_same_v<Weight, long double> ||
					(std::numeric_limits<Weight>::digits > std::numeric_limits<double>::digits),
				long double, double>;

			std::size_t positiveCount = 0;
			for (auto it = first; it != last; ++it)
			{
				const Weight weight = *it;
				if constexpr (std::is_floating_point_v<Weight>)
				{
					if (!std::isfinite(weight) || weight < 0)
						throw std::invalid_argument("RandWeightedSampleIndices: weights must be finite and non-negative");
				}
				else if constexpr (std::is_signed_v<Weight>)
				{
					if (weight < 0)
						throw std::invalid_argument("RandWeightedSampleIndices: weights must be non-negative");
				}
				if (weight > 0)
					++positiveCount;
			}
			if (count > positiveCount)
				throw std::invalid_argument("RandWeightedSampleIndices: count exceeds the number of positive weights");

			std::vector<std::size_t> indices;
			indices.reserve(count);
			std::size_t index = 0;
			if (count == positiveCount)
			{
				for (; first != last; ++first, ++index)
				{
					const Weight weight = *first;
					if (weight > 0)
						indices.push_back(index);
				}
				return indices;
			}

			std::vector<WeightedSampleEntry<Work>> heap;
			heap.reserve(count);
			auto& engine = getEngine();
			for (; first != last; ++first, ++index)
			{
				const Weight weight = *first;
				if (weight == 0)
					continue;
				const double u = WeightedSampleOpenUnit(engine);
				// 指数等待时间在对数域排序，避免直接除以极端权重。
				const auto key = static_cast<Work>(std::log(-std::log(u)))
					- std::log(static_cast<Work>(weight));
				const WeightedSampleEntry<Work> entry{key, index};
				if (heap.size() < count)
				{
					heap.push_back(entry);
					std::push_heap(heap.begin(), heap.end());
				}
				else if (entry < heap.front())
				{
					std::pop_heap(heap.begin(), heap.end());
					heap.back() = entry;
					std::push_heap(heap.begin(), heap.end());
				}
			}

			for (const auto& entry : heap)
				indices.push_back(entry.index);
			std::sort(indices.begin(), indices.end());
			return indices;
		}
