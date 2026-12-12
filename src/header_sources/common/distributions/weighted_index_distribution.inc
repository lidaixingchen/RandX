	private:
		struct State
		{
			explicit State(detail::PreparedWeights<std::size_t> prepared)
				: distribution(prepared.normalized_weights.begin(), prepared.normalized_weights.end()),
				  activeIndices(std::move(prepared.active_indices))
			{}

			std::discrete_distribution<std::size_t> distribution;
			std::vector<std::size_t> activeIndices;
		};

		std::unique_ptr<State> state_;

	public:
		/// @brief 校验并保存权重对应的分布和原下标映射
		/// @throws std::invalid_argument 权重为空、含负值或非有限值、或没有正权重
		/// @throws std::range_error 正权重归一化后下溢至零
		template <class WeightContainer,
			std::enable_if_t<detail::is_weight_range_v<WeightContainer>, int> = 0,
			class = decltype(std::empty(std::declval<const WeightContainer&>()) ? true : false)>
		explicit WeightedIndexDistribution(const WeightContainer& weights)
			: state_(std::make_unique<State>(detail::PrepareWeights<
				WeightContainer, std::size_t, detail::WeightRangeValue<WeightContainer>>(weights)))
		{}

		WeightedIndexDistribution(const WeightedIndexDistribution& other)
			: state_(other.state_ ? std::make_unique<State>(*other.state_) : nullptr)
		{}

		WeightedIndexDistribution(WeightedIndexDistribution&&) noexcept = default;

		WeightedIndexDistribution& operator=(const WeightedIndexDistribution& other)
		{
			if (this != &other)
			{
				WeightedIndexDistribution replacement(other);
				state_.swap(replacement.state_);
			}
			return *this;
		}

		WeightedIndexDistribution& operator=(WeightedIndexDistribution&&) noexcept = default;
