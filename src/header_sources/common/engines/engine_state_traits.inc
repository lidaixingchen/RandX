	/// @brief 判断引擎状态能否经序列化接口恢复；自定义引擎可以特化此类。
	template <class Engine>
	struct EngineStateTraits
	{
		[[nodiscard]]
		static constexpr bool IsValid(const typename Engine::state_type& state) noexcept
		{
			if constexpr (detail::EngineStatePolicy<std::remove_cv_t<Engine>>::AllowsZeroState)
			{
				return true;
			}
			else
			{
				return detail::IsValidState(state);
			}
		}
	};
