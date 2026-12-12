	template <std::integral T, detail::RandomEngine Engine>
		requires (!std::same_as<std::remove_cv_t<T>, bool>)
	[[nodiscard]]
	inline T RandInt(Engine& engine, T min, T max);

	// @randx-include ../../common/convenience/rand_element_input.inc
	/// @defgroup containers 容器操作
	/// @brief RandElement / RandSample / RandShuffle / RandPermutation / RandFill / RandVector
	/// @{

	/// @brief 从容器中随机取一个元素（左值容器，返回引用）
	/// @param c 源容器（需支持 operator[] 和 size()）
	/// @return 容器中随机选取的一个元素的引用
	/// @throw std::invalid_argument 容器为空时抛出
	template <class Container>
		requires detail::IndexedRandomAccessContainer<Container>
	[[nodiscard]]
	inline decltype(auto) RandElement(Container& c)
// @randx-include ../../common/convenience/rand_element_body.inc

	/// @brief 从容器中随机取一个元素（右值容器，按值返回以避免悬垂引用）
	/// @param c 源容器（需支持 operator[] 和 size()）
	/// @return 容器中随机选取的一个元素的副本
	/// @throw std::invalid_argument 容器为空时抛出
	template <class Container>
		requires detail::ValueReturningIndexedRandomAccessContainer<Container>
	[[nodiscard]]
	inline std::ranges::range_value_t<Container> RandElement(Container&& c)
// @randx-include ../../common/convenience/rand_element_body.inc

	/// @brief 从迭代器范围内随机取一个元素（随机访问迭代器：O(1) 直接定位）
	/// @param first 范围起始迭代器
	/// @param last 范围结束迭代器
	/// @return 指向随机选取元素的迭代器
	/// @throw std::invalid_argument 范围为空时抛出
	template <std::random_access_iterator It, std::sized_sentinel_for<It> Sentinel>
	[[nodiscard]]
	inline It RandElement(It first, Sentinel last)
	{
		using Diff = std::iter_difference_t<It>;
		const Diff n = static_cast<Diff>(last - first);
		if (n <= 0)
			throw std::invalid_argument("RandElement: empty range");
		return std::next(first, RandInt<Diff>(Diff{0}, n - 1));
	}

	/// @brief 从迭代器范围内随机取一个元素（输入迭代器：O(n) reservoir sampling）
	/// @param first 范围起始迭代器
	/// @param last 范围结束迭代器/哨兵
	/// @return 随机选取的元素值
	/// @throw std::invalid_argument 范围为空时抛出
	template <std::input_iterator It, std::sentinel_for<It> Sentinel>
		requires (!std::random_access_iterator<It> || !std::sized_sentinel_for<Sentinel, It>)
			&& detail::ReservoirElementIterator<It>
	[[nodiscard]]
	inline std::iter_value_t<It> RandElement(It first, Sentinel last)
	{
		using Diff = std::iter_difference_t<It>;
		using T = std::iter_value_t<It>;
		return detail::RandElementInput<T, Diff>(first, last,
			[]() -> Xoshiro256StarStar& { return DefaultEngine(); });
	}

	/// @brief 从迭代器范围内随机取一个元素（指定引擎，随机访问迭代器）
	/// @param engine 自定义随机数引擎
	/// @param first 范围起始迭代器
	/// @param last 范围结束迭代器/哨兵
	/// @return 指向随机选取元素的迭代器
	template <std::random_access_iterator It, std::sized_sentinel_for<It> Sentinel, detail::RandomEngine Engine>
	[[nodiscard]]
	inline It RandElement(Engine& engine, It first, Sentinel last)
	{
		using Diff = std::iter_difference_t<It>;
		const Diff n = static_cast<Diff>(last - first);
		if (n <= 0)
			throw std::invalid_argument("RandElement: empty range");
		return std::next(first, RandInt<Diff>(engine, Diff{0}, n - 1));
	}

	/// @brief 从迭代器范围内随机取一个元素（指定引擎，输入迭代器）
	/// @param engine 自定义随机数引擎
	/// @param first 范围起始迭代器
	/// @param last 范围结束迭代器/哨兵
	/// @return 随机选取的元素值
	template <std::input_iterator It, std::sentinel_for<It> Sentinel, detail::RandomEngine Engine>
		requires (!std::random_access_iterator<It> || !std::sized_sentinel_for<Sentinel, It>)
			&& detail::ReservoirElementIterator<It>
	[[nodiscard]]
	inline std::iter_value_t<It> RandElement(Engine& engine, It first, Sentinel last)
	{
		using Diff = std::iter_difference_t<It>;
		using T = std::iter_value_t<It>;
		return detail::RandElementInput<T, Diff>(first, last,
			[&engine]() -> Engine& { return engine; });
	}


	/// @}
