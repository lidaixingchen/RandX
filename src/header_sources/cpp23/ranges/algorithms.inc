	/// @defgroup ranges Ranges 风格 API
	/// @brief 接受整个 range 对象而非迭代器对，与 STL ranges 算法无缝组合（C++23 专属）
	/// @{

	namespace ranges
	{
		/// @brief 随机选取一个元素并返回元素值拷贝
		/// @param r 源 range（需满足 sized_range 或 forward_range）
		/// @return 随机选取的元素值拷贝
		/// @note 随机访问迭代器入口返回迭代器，输入迭代器入口与 ranges 入口返回元素值。
		template <std::ranges::input_range R>
			requires (std::ranges::sized_range<R> || std::ranges::forward_range<R>)
				&& std::is_copy_constructible_v<std::ranges::range_value_t<R>>
				&& std::is_convertible_v<
					std::ranges::range_reference_t<R>, std::ranges::range_value_t<R>>
				&& ((std::random_access_iterator<std::ranges::iterator_t<R>>
					&& std::sized_sentinel_for<std::ranges::sentinel_t<R>, std::ranges::iterator_t<R>>)
					|| detail::ReservoirElementIterator<std::ranges::iterator_t<R>>)
		[[nodiscard]]
		inline std::ranges::range_value_t<R>
		RandElement(R&& r)
		{
			using I = std::ranges::iterator_t<R>;
			using S = std::ranges::sentinel_t<R>;
			if constexpr (std::random_access_iterator<I> && std::sized_sentinel_for<S, I>)
				return *RandX::RandElement(std::ranges::begin(r), std::ranges::end(r));
			else
				return RandX::RandElement(std::ranges::begin(r), std::ranges::end(r));
		}

		/// @brief 随机选取一个元素（指定引擎重载）
		/// @param engine 自定义随机数引擎
		/// @param r 源 range（需满足 sized_range 或 forward_range）
		/// @return 随机选取的元素值拷贝
		template <detail::RandomEngine Engine, std::ranges::input_range R>
			requires (std::ranges::sized_range<R> || std::ranges::forward_range<R>)
				&& std::is_copy_constructible_v<std::ranges::range_value_t<R>>
				&& std::is_convertible_v<
					std::ranges::range_reference_t<R>, std::ranges::range_value_t<R>>
				&& ((std::random_access_iterator<std::ranges::iterator_t<R>>
					&& std::sized_sentinel_for<std::ranges::sentinel_t<R>, std::ranges::iterator_t<R>>)
					|| detail::ReservoirElementIterator<std::ranges::iterator_t<R>>)
		[[nodiscard]]
		inline std::ranges::range_value_t<R>
		RandElement(Engine& engine, R&& r)
		{
			using I = std::ranges::iterator_t<R>;
			using S = std::ranges::sentinel_t<R>;
			if constexpr (std::random_access_iterator<I> && std::sized_sentinel_for<S, I>)
				return *RandX::RandElement(engine, std::ranges::begin(r), std::ranges::end(r));
			else
				return RandX::RandElement(engine, std::ranges::begin(r), std::ranges::end(r));
		}

		/// @brief 无放回抽样（复用迭代器版实现，自动选择 random_access / input 路径）
		/// @note 输入迭代器路径要求元素可由迭代器引用复制构造并赋值
		/// @param r 源 range
		/// @param n 抽取数量
		/// @return 含 n 个随机选取元素的 vector
		template <std::ranges::input_range R>
			requires detail::SampleableRandSampleIterator<std::ranges::iterator_t<R>>
		[[nodiscard]]
		inline std::vector<std::ranges::range_value_t<R>>
		RandSample(R&& r, std::ranges::range_difference_t<R> n)
		{
			return RandX::RandSample(std::ranges::begin(r), std::ranges::end(r), n);
		}

		/// @brief 随机打乱 range（要求 random_access + sized + permutable）
		/// @param r 待打乱的 range
		template <std::ranges::random_access_range R>
			requires std::ranges::sized_range<R> && std::permutable<std::ranges::iterator_t<R>>
		inline void
		RandShuffle(R&& r)
		{
			std::ranges::shuffle(r, RandX::DefaultEngine());
		}

		/// @brief 用随机数填充 range
		/// @param r 目标 range
		/// @param min 随机数下界
		/// @param max 随机数上界
		/// @note T 从 min/max 推导：RandFill(v, 0, 99) -> T=int; RandFill(v, 0.0, 1.0) -> T=double
		template <class T, std::ranges::output_range<const T&> R>
				requires requires(R& range, T lower, T upper) {
					RandX::RandFill(std::ranges::begin(range), std::ranges::end(range), lower, upper);
				}
		inline void
		RandFill(R&& r, T min, T max)
		{
			RandX::RandFill(std::ranges::begin(r), std::ranges::end(r), min, max);
		}
	}

	/// @}
