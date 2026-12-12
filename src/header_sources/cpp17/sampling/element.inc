	template <class T, class Engine,
		std::enable_if_t<std::is_integral_v<T>
			&& !std::is_same_v<std::remove_cv_t<T>, bool>
			&& detail::is_random_engine_v<Engine>>* = nullptr>
	[[nodiscard]]
	inline T RandInt(Engine& engine, T min, T max);

	// @randx-include ../../common/convenience/rand_element_input.inc
	/// @defgroup containers 容器操作
	/// @brief RandElement / RandSample / RandShuffle / RandPermutation / RandFill / RandVector

	/// @brief 从容器中随机取一个元素（左值容器，返回引用）
	/// @param c 源容器（需支持 operator[] 和 size()）
	/// @return 容器中随机选取的一个元素的引用
	/// @throw std::invalid_argument 容器为空时抛出
	template <class Container,
		std::enable_if_t<detail::is_indexable_random_access_container_v<Container>>* = nullptr>
	[[nodiscard]]
	inline decltype(auto) RandElement(Container& c)
// @randx-include ../../common/convenience/rand_element_body.inc

	/// @brief 从容器中随机取一个元素（右值容器，按值返回以避免悬垂引用）
	/// @param c 源容器（需支持 operator[] 和 size()）
	/// @return 容器中随机选取的一个元素的副本
	/// @throw std::invalid_argument 容器为空时抛出
	template <class Container,
		std::enable_if_t<detail::is_value_returning_random_access_container_v<Container>>* = nullptr>
	[[nodiscard]]
	inline typename std::iterator_traits<decltype(std::begin(std::declval<Container&>()))>::value_type RandElement(Container&& c)
// @randx-include ../../common/convenience/rand_element_body.inc

	/// @brief 从迭代器范围内随机取一个元素（随机访问迭代器：O(1) 直接定位）
	/// @param first 范围起始迭代器
	/// @param last 范围结束迭代器
	/// @return 指向随机选取元素的迭代器
	/// @throw std::invalid_argument 范围为空时抛出
	template <class It,
		std::enable_if_t<detail::is_random_access_iterator_v<It>>* = nullptr>
	[[nodiscard]]
	inline It RandElement(It first, It last)
	{
		using Diff = typename std::iterator_traits<It>::difference_type;
		const Diff n = std::distance(first, last);
		if (n <= 0)
			throw std::invalid_argument("RandElement: empty range");
		return std::next(first, RandInt<Diff>(Diff{0}, n - 1));
	}

	/// @brief 从迭代器范围内随机取一个元素（输入迭代器：O(n) reservoir sampling）
	/// @param first 范围起始迭代器
	/// @param last 范围结束迭代器
	/// @return 随机选取的元素值
	/// @throw std::invalid_argument 范围为空时抛出
	template <class It,
		std::enable_if_t<!detail::is_random_access_iterator_v<It>
			&& detail::is_reservoir_element_iterator_v<It>>* = nullptr>
	[[nodiscard]]
	inline typename std::iterator_traits<It>::value_type RandElement(It first, It last)
	{
		using Diff = typename std::iterator_traits<It>::difference_type;
		using T = typename std::iterator_traits<It>::value_type;
		return detail::RandElementInput<T, Diff>(first, last,
			[]() -> Xoshiro256StarStar& { return DefaultEngine(); });
	}

	/// @brief 从迭代器范围内随机取一个元素（指定引擎，随机访问迭代器）
	/// @param engine 自定义随机数引擎
	/// @param first 范围起始迭代器
	/// @param last 范围结束迭代器
	/// @return 指向随机选取元素的迭代器
	template <class It, class Engine,
		std::enable_if_t<detail::is_random_access_iterator_v<It> && detail::is_random_engine_v<Engine>>* = nullptr>
	[[nodiscard]]
	inline It RandElement(Engine& engine, It first, It last)
	{
		using Diff = typename std::iterator_traits<It>::difference_type;
		const Diff n = std::distance(first, last);
		if (n <= 0)
			throw std::invalid_argument("RandElement: empty range");
		return std::next(first, RandInt<Diff>(engine, Diff{0}, n - 1));
	}

	/// @brief 从迭代器范围内随机取一个元素（指定引擎，输入迭代器）
	/// @param engine 自定义随机数引擎
	/// @param first 范围起始迭代器
	/// @param last 范围结束迭代器
	/// @return 随机选取的元素值
	template <class It, class Engine,
		std::enable_if_t<!detail::is_random_access_iterator_v<It>
			&& detail::is_reservoir_element_iterator_v<It>
			&& detail::is_random_engine_v<Engine>>* = nullptr>
	[[nodiscard]]
	inline typename std::iterator_traits<It>::value_type RandElement(Engine& engine, It first, It last)
	{
		using Diff = typename std::iterator_traits<It>::difference_type;
		using T = typename std::iterator_traits<It>::value_type;
		return detail::RandElementInput<T, Diff>(first, last,
			[&engine]() -> Engine& { return engine; });
	}
