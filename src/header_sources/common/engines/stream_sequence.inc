	class StreamSequence
	{
	public:
		explicit constexpr StreamSequence(std::uint64_t seed = DefaultSeed, std::uint64_t firstId = 0)
			: segmentStart_(MakeStreamEngine<Engine>(firstId & ~detail::StreamIdLowMask, seed)),
			  current_(segmentStart_),
			  nextId_(firstId)
		{
			detail::ApplyStreamIdJumps(current_, firstId & detail::StreamIdLowMask);
		}

		[[nodiscard]]
		constexpr Engine next()
		{
			if (exhausted_)
				throw std::overflow_error("RandX::StreamSequence exhausted");

			Engine result = current_;
			if (nextId_ == (std::numeric_limits<std::uint64_t>::max)())
			{
				exhausted_ = true;
				return result;
			}

			++nextId_;
			if ((nextId_ & detail::StreamIdLowMask) == 0)
			{
				// 低位进位后，新分段从前一分段的起点执行长跳跃。
				segmentStart_.longJump();
				current_ = segmentStart_;
			}
			else
			{
				current_.jump();
			}
			return result;
		}

		[[nodiscard]]
		constexpr std::optional<std::uint64_t> next_id() const noexcept
		{
			if (exhausted_)
				return std::nullopt;
			return nextId_;
		}

		[[nodiscard]]
		constexpr bool exhausted() const noexcept
		{
			return exhausted_;
		}

	private:
		Engine segmentStart_;
		Engine current_;
		std::uint64_t nextId_;
		bool exhausted_ = false;
	};
