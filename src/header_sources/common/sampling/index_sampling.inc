	namespace detail
	{
		inline std::vector<std::size_t> MakeIndexPopulation(std::size_t size)
		{
			std::vector<std::size_t> indices(size);
			std::iota(indices.begin(), indices.end(), std::size_t{0});
			return indices;
		}

		template <class GetEngine, class Draw>
		std::vector<std::size_t> SampleIndexPopulation(
			std::size_t populationSize, std::size_t count, GetEngine getEngine, Draw draw)
		{
			if (count == 0 || populationSize == 0)
				return {};
			if (count >= populationSize)
				return MakeIndexPopulation(populationSize);

			std::vector<std::size_t> result;
			result.reserve(count);
			auto& engine = getEngine();

			if (populationSize - count <= count)
			{
				auto indices = MakeIndexPopulation(populationSize);
				for (auto remaining = populationSize; result.size() < count; --remaining)
				{
					const auto selected = draw(engine, remaining - 1);
					result.push_back(indices[selected]);
					indices[selected] = indices[remaining - 1];
				}
			}
			else
			{
				// 虚拟索引数组只存储被移动且仍可抽取的位置。
				std::unordered_map<std::size_t, std::size_t> moved;
				moved.reserve(count);
				for (auto remaining = populationSize; result.size() < count; --remaining)
				{
					const auto tail = remaining - 1;
					const auto selected = draw(engine, tail);
					const auto entry = moved.find(selected);
					result.push_back(entry == moved.end() ? selected : entry->second);

					const auto last = moved.find(tail);
					const auto replacement = last == moved.end() ? tail : last->second;
					if (last != moved.end())
						moved.erase(last);
					if (selected != tail)
						moved.insert_or_assign(selected, replacement);
				}
			}
			return result;
		}

		template <class GetEngine>
		std::vector<std::size_t> SampleOrdinaryIndexPopulation(
			std::size_t populationSize, std::size_t count, GetEngine getEngine)
		{
			return SampleIndexPopulation(populationSize, count, getEngine,
				[](auto& engine, std::size_t upper)
				{
					std::uniform_int_distribution<std::uint64_t> dist(0, upper);
					return static_cast<std::size_t>(dist(engine));
				});
		}
	}

	/// @brief 从 [0, populationSize) 无放回抽取索引，使用当前线程默认引擎
	/// @return 部分抽取按选中顺序返回，全量抽取按索引升序返回
	[[nodiscard]]
	inline std::vector<std::size_t> RandSampleIndices(std::size_t populationSize, std::size_t count)
	{
		return detail::SampleOrdinaryIndexPopulation(populationSize, count,
			[]() -> auto& { return DefaultEngine(); });
	}
