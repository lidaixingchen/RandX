		template <class Index>
		struct PreparedWeights
		{
			std::vector<Index> active_indices;
			std::vector<double> normalized_weights;
		};

		template <class WeightContainer, class Index = typename WeightContainer::size_type,
			class RawWeightType = typename WeightContainer::value_type>
		[[nodiscard]]
		inline PreparedWeights<Index> PrepareWeights(const WeightContainer& weights)
		{
			if (std::empty(weights))
			{
				throw std::invalid_argument("RandWeighted: weights container cannot be empty");
			}

			using WeightType = std::remove_cv_t<RawWeightType>;

			static_assert(IsWeightValue<WeightType>,
				"RandWeighted: weight element type must be a non-bool arithmetic type");

			using WorkType = std::conditional_t<
				(std::numeric_limits<long double>::digits > std::numeric_limits<double>::digits ||
				 std::numeric_limits<long double>::max_exponent > std::numeric_limits<double>::max_exponent),
				long double, double>;

			const auto visitWeights = [&](auto visit)
			{
				if constexpr (is_weight_range_v<WeightContainer>)
					VisitWeightRange(weights, visit);
				else
				{
					// 单次抽取还支持只有范围 for 所需操作的容器。
					for (const WeightType weight : weights)
						visit(weight);
				}
			};

			WorkType maxWeight = 0;
			visitWeights([&](const WeightType w)
			{
				if constexpr (std::is_floating_point_v<WeightType>)
				{
					if (!std::isfinite(w) || w < 0)
					{
						throw std::invalid_argument("RandWeighted: weights must be finite and non-negative");
					}
				}
				else
				{
					if (w < 0)
					{
						throw std::invalid_argument("RandWeighted: weights must be non-negative");
					}
				}

				const auto val = static_cast<WorkType>(w);
				if (val > maxWeight)
				{
					maxWeight = val;
				}
			});

			if (maxWeight <= 0)
			{
				throw std::invalid_argument("RandWeighted: at least one weight must be strictly positive");
			}

			PreparedWeights<Index> result;
			Index currentIndex = 0;

			visitWeights([&](const WeightType w)
			{
				if (w > 0)
				{
					const WorkType scaled = static_cast<WorkType>(w) / maxWeight;
					const double doubleWeight = static_cast<double>(scaled);
					if (doubleWeight <= 0.0)
					{
						throw std::range_error("RandWeighted: positive weight underflowed to zero after normalization");
					}
					result.active_indices.push_back(currentIndex);
					result.normalized_weights.push_back(doubleWeight);
				}
				++currentIndex;
			});

			return result;
		}

		template <class WeightContainer, class GetEngine>
		inline typename WeightContainer::size_type DrawWeightedIndex(
			const WeightContainer& weights, GetEngine getEngine)
		{
			const auto prepared = PrepareWeights(weights);
			std::discrete_distribution<std::size_t> dist(
				prepared.normalized_weights.begin(), prepared.normalized_weights.end());
			return prepared.active_indices[dist(getEngine())];
		}
