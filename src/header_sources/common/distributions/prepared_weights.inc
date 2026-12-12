		template <class C, class = void>
		struct IsWeightContainer : std::false_type {};

		template <class C>
		struct IsWeightContainer<C, std::void_t<
			typename C::value_type,
			decltype(std::declval<const C&>().empty()),
			decltype(std::begin(std::declval<const C&>())),
			decltype(std::end(std::declval<const C&>())),
			typename std::iterator_traits<decltype(std::begin(std::declval<const C&>()))>::iterator_category>>
			: std::bool_constant<
				std::is_arithmetic_v<typename C::value_type> &&
				!std::is_same_v<std::remove_cv_t<typename C::value_type>, bool> &&
				std::is_base_of_v<std::forward_iterator_tag,
					typename std::iterator_traits<decltype(std::begin(std::declval<const C&>()))>::iterator_category>> {};

		template <class Index>
		struct PreparedWeights
		{
			std::vector<Index> active_indices;
			std::vector<double> normalized_weights;
		};

		template <class WeightContainer, class Index = typename WeightContainer::size_type>
		[[nodiscard]]
		inline PreparedWeights<Index> PrepareWeights(const WeightContainer& weights)
		{
			if (weights.empty())
			{
				throw std::invalid_argument("RandWeighted: weights container cannot be empty");
			}

			using RawWeightType = typename WeightContainer::value_type;
			using WeightType = std::remove_cv_t<RawWeightType>;

			static_assert(std::is_arithmetic_v<WeightType> && !std::is_same_v<WeightType, bool>,
				"RandWeighted: weight element type must be a non-bool arithmetic type");

			using WorkType = std::conditional_t<
				(std::numeric_limits<long double>::digits > std::numeric_limits<double>::digits ||
				 std::numeric_limits<long double>::max_exponent > std::numeric_limits<double>::max_exponent),
				long double, double>;

			WorkType maxWeight = 0;
			for (const auto& w : weights)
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
			}

			if (maxWeight <= 0)
			{
				throw std::invalid_argument("RandWeighted: at least one weight must be strictly positive");
			}

			PreparedWeights<Index> result;
			Index currentIndex = 0;

			for (const auto& w : weights)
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
			}

			return result;
		}
