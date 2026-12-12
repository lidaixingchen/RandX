			[[nodiscard]]
			static constexpr result_type min() noexcept
			{
				return std::numeric_limits<result_type>::lowest();
			}

			[[nodiscard]]
			static constexpr result_type max() noexcept
			{
				return std::numeric_limits<result_type>::max();
			}

			constexpr void discard(unsigned long long z) noexcept
			{
				for (unsigned long long i = 0; i < z; ++i)
					static_cast<Derived*>(this)->operator()();
			}

			[[nodiscard]]
			constexpr state_type serialize() const noexcept
			{
				return s_;
			}

			constexpr void deserialize(const state_type& s) noexcept
			{
				s_ = s;
				if constexpr (!EngineStatePolicy<Derived>::AllowsZeroState)
				{
					if (IsAllZero(s_))
					{
						s_[0] = static_cast<ResultType>(1);
					}
					assert(!IsAllZero(s_) && "absorbing all-zero state");
				}
			}
