		template <class T>
		inline constexpr bool IsWeightValue =
			std::is_arithmetic_v<T> && !std::is_same_v<std::remove_cv_t<T>, bool>;
