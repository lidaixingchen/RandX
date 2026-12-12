	/// @brief 生成 N 位随机整数
	/// @tparam N 位数（1-64，且不超过 T 的位宽）
	/// @return 均匀分布于 [0, 2^N) 的随机整数
	template <int N, std::integral T = std::uint64_t>
		requires (!std::same_as<std::remove_cv_t<T>, bool>) && (N > 0) && (N <= 64) && (N <= std::numeric_limits<T>::digits)
	[[nodiscard]]
	inline T RandBits()
// @randx-include ../../common/convenience/rand_bits_02_body.inc

	/// @brief 生成 N 位随机整数（指定引擎重载）
	/// @tparam N 位数（1-64，且不超过 T 的位宽）
	/// @param engine 自定义随机数引擎
	/// @return 均匀分布于 [0, 2^N) 的随机整数
	template <int N, std::integral T = std::uint64_t, detail::RandomEngine Engine>
		requires (!std::same_as<std::remove_cv_t<T>, bool>) && (N > 0) && (N <= 64) && (N <= std::numeric_limits<T>::digits)
	[[nodiscard]]
	inline T RandBits(Engine& engine)
// @randx-include ../../common/convenience/rand_bits_body.inc

	/// @brief 生成随机 UUID v4 字符串
	/// @return 格式为 xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx 的 UUID 字符串
	/// @warning 使用默认 PRNG（非 CSPRNG），不适用于安全敏感标识符；
	///          安全场景请改用 ChaCha20 引擎重载或 SecureRandomBytes
	template <detail::RandomEngine Engine>
	[[nodiscard]]
	inline std::string RandUUID(Engine& engine)
// @randx-include ../../common/convenience/rand_uuid_body.inc

// @randx-include ../../common/convenience/rand_uuid_definition.inc
