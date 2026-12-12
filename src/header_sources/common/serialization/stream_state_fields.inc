		template <class Stream, class Operation>
		void WithStreamStateFields(Stream& stream, const Operation& operation)
		{
			using CharT = typename Stream::char_type;
			if constexpr (std::is_same_v<CharT, char> || std::is_same_v<CharT, wchar_t>)
			{
				const auto locale = stream.getloc();
				const auto& punctuation = std::use_facet<std::numpunct<CharT>>(locale);
				if (punctuation.thousands_sep() == stream.widen(' ') && !punctuation.grouping().empty())
				{
					// 数字分组和状态字使用同一种空格时，借用缓冲区并单独设置数值区域。
					Stream fields(nullptr);
					fields.imbue(std::locale(locale, std::locale::classic(), std::locale::numeric));
					fields.rdbuf(stream.rdbuf());
					fields.flags(stream.flags());
					fields.fill(stream.fill());
					fields.tie(stream.tie());
					fields.exceptions(stream.exceptions());

					try
					{
						operation(fields);
					}
					catch (...)
					{
						// 先同步流状态，再保留字段操作本身抛出的异常。
						try { stream.setstate(fields.rdstate()); }
						catch (const std::ios_base::failure&) {}
						throw;
					}
					stream.setstate(fields.rdstate());
					return;
				}
			}
			operation(stream);
		}
