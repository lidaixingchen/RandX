	////////////////////////////////////////////////////////////////
	//
	//	RandChar / RandString 预设字符集
	//
	//	提供常用字符集枚举，避免手写 ASCII 范围或字符串。
	//

	// 预设字符集枚举
// @randx-include ../../common/convenience/char_set_definition.inc

	namespace detail
	{
		// 返回预设字符集的字符串视图（零拷贝，指向静态存储）
// @randx-include ../../common/convenience/char_set_string_definition.inc
	}

	/// @brief 从预设字符集随机取一个字符
	/// @param cs 预设字符集枚举
	/// @return 从字符集中均匀选取的 char（预设集均为 ASCII 范围）
	/// @throw std::invalid_argument 字符集为空时抛出
// @randx-include ../../common/convenience/rand_char_definition.inc

	/// @brief 从预设字符集随机取一个字符（指定引擎重载）
	/// @param engine 自定义随机数引擎
	/// @param cs 预设字符集枚举
	/// @return 从字符集中均匀选取的 char
	template <detail::RandomEngine Engine>
	[[nodiscard]]
	inline char RandChar(Engine& engine, CharSet cs)
// @randx-include ../../common/convenience/rand_char_body.inc
