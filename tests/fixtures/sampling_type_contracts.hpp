#ifndef RANDX_TESTS_FIXTURES_SAMPLING_TYPE_CONTRACTS_HPP
#define RANDX_TESTS_FIXTURES_SAMPLING_TYPE_CONTRACTS_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <memory>
#include <vector>

#if __cplusplus >= 202002L || (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L)
#include <concepts>
#endif

namespace RandXTest
{
namespace SamplingTypeFixtures
{
inline constexpr std::size_t kSizedIndexedValueCount{3};
inline constexpr std::size_t kEmptySizedIndexedValueCount{0};
inline constexpr std::size_t kShortReservoirValueCount{2};
inline constexpr int kFirstSizedIndexedValue{17};
inline constexpr int kSecondSizedIndexedValue{29};
inline constexpr int kThirdSizedIndexedValue{43};
inline constexpr int kFirstReservoirValue{59};
inline constexpr int kSecondReservoirValue{61};

#if defined(_MSVC_STL_VERSION)
inline constexpr bool kCopyOnlyVectorGrowthAvailable = false;
#else
inline constexpr bool kCopyOnlyVectorGrowthAvailable = true;
#endif

class SizedIndexedContainer
{
public:
	using size_type = std::size_t;

	explicit SizedIndexedContainer(size_type count = kSizedIndexedValueCount) noexcept
		: count_(count) {}

	[[nodiscard]] size_type size() const noexcept { return count_; }
	[[nodiscard]] int* begin() noexcept { return values_.data(); }
	[[nodiscard]] const int* begin() const noexcept { return values_.data(); }
	[[nodiscard]] int* end() noexcept { return values_.data() + count_; }
	[[nodiscard]] const int* end() const noexcept { return values_.data() + count_; }
	[[nodiscard]] int& operator[](size_type index) noexcept { return values_[index]; }
	[[nodiscard]] const int& operator[](size_type index) const noexcept { return values_[index]; }

private:
	std::array<int, kSizedIndexedValueCount> values_{
		kFirstSizedIndexedValue,
		kSecondSizedIndexedValue,
		kThirdSizedIndexedValue};
	size_type count_;
};

class MutableOnlyRandomAccessRange
{
public:
	using iterator = std::vector<int>::iterator;

	MutableOnlyRandomAccessRange()
		: values_{
			kFirstSizedIndexedValue,
			kSecondSizedIndexedValue,
			kThirdSizedIndexedValue} {}

	[[nodiscard]] iterator begin() noexcept { return values_.begin(); }
	[[nodiscard]] iterator end() noexcept { return values_.end(); }
	[[nodiscard]] std::size_t size() const noexcept { return values_.size(); }

private:
	std::vector<int> values_;
};

struct HeterogeneousEndSentinel
{
	const int* end{};

	friend bool operator==(const int* current, HeterogeneousEndSentinel sentinel) noexcept
	{
		return current == sentinel.end;
	}

	friend bool operator==(HeterogeneousEndSentinel sentinel, const int* current) noexcept
	{
		return current == sentinel;
	}
};

class HeterogeneousEndContainer
{
public:
	using size_type = std::size_t;

	[[nodiscard]] const int* begin() const noexcept { return values_.data(); }
	[[nodiscard]] HeterogeneousEndSentinel end() const noexcept
	{
		return { values_.data() + values_.size() };
	}
	[[nodiscard]] size_type size() const noexcept { return values_.size(); }
	[[nodiscard]] const int& operator[](size_type index) const noexcept { return values_[index]; }

private:
	std::array<int, kSizedIndexedValueCount> values_{
		kFirstSizedIndexedValue,
		kSecondSizedIndexedValue,
		kThirdSizedIndexedValue};
};

struct ProxyCommonReference {};

struct ProxySampleValue
{
	int value{};

	operator ProxyCommonReference() const noexcept { return {}; }
};

struct ProxySampleReadProxy
{
	const ProxySampleValue* source{};

	operator ProxyCommonReference() const noexcept { return {}; }
};

class ProxySampleIterator
{
public:
	using iterator_category = std::random_access_iterator_tag;
	using iterator_concept = std::random_access_iterator_tag;
	using value_type = ProxySampleValue;
	using difference_type = std::ptrdiff_t;
	using pointer = void;
	using reference = ProxySampleReadProxy;

	const ProxySampleValue* data{};
	difference_type index{};

	[[nodiscard]] reference operator*() const noexcept { return { data + index }; }
	[[nodiscard]] reference operator[](difference_type offset) const noexcept { return { data + index + offset }; }
	ProxySampleIterator& operator++() noexcept { ++index; return *this; }
	ProxySampleIterator operator++(int) noexcept { auto previous = *this; ++*this; return previous; }
	ProxySampleIterator& operator--() noexcept { --index; return *this; }
	ProxySampleIterator operator--(int) noexcept { auto previous = *this; --*this; return previous; }
	ProxySampleIterator& operator+=(difference_type offset) noexcept { index += offset; return *this; }
	ProxySampleIterator& operator-=(difference_type offset) noexcept { index -= offset; return *this; }

	friend ProxySampleIterator operator+(ProxySampleIterator iterator, difference_type offset) noexcept
	{
		iterator += offset;
		return iterator;
	}
	friend ProxySampleIterator operator+(difference_type offset, ProxySampleIterator iterator) noexcept
	{
		iterator += offset;
		return iterator;
	}
	friend ProxySampleIterator operator-(ProxySampleIterator iterator, difference_type offset) noexcept
	{
		iterator -= offset;
		return iterator;
	}
	friend difference_type operator-(ProxySampleIterator left, ProxySampleIterator right) noexcept
	{
		return left.index - right.index;
	}
	friend bool operator==(ProxySampleIterator left, ProxySampleIterator right) noexcept
	{
		return left.index == right.index;
	}
	friend bool operator!=(ProxySampleIterator left, ProxySampleIterator right) noexcept
	{
		return !(left == right);
	}
	friend bool operator<(ProxySampleIterator left, ProxySampleIterator right) noexcept
	{
		return left.index < right.index;
	}
	friend bool operator>(ProxySampleIterator left, ProxySampleIterator right) noexcept
	{
		return right < left;
	}
	friend bool operator<=(ProxySampleIterator left, ProxySampleIterator right) noexcept
	{
		return !(right < left);
	}
	friend bool operator>=(ProxySampleIterator left, ProxySampleIterator right) noexcept
	{
		return !(left < right);
	}
};

class NonConvertibleProxyRange
{
public:
	using size_type = std::size_t;

	[[nodiscard]] ProxySampleIterator begin() const noexcept { return { values_.data(), 0 }; }
	[[nodiscard]] ProxySampleIterator end() const noexcept
	{
		return { values_.data(), static_cast<std::ptrdiff_t>(values_.size()) };
	}
	[[nodiscard]] size_type size() const noexcept { return values_.size(); }
	[[nodiscard]] ProxySampleReadProxy operator[](size_type index) const noexcept
	{
		return { values_.data() + index };
	}

private:
	std::array<ProxySampleValue, kSizedIndexedValueCount> values_{{
		{kFirstSizedIndexedValue}, {kSecondSizedIndexedValue}, {kThirdSizedIndexedValue}}};
};

struct CopyOnlyProxyValue;

struct CopyOnlyProxyReadProxy
{
	const CopyOnlyProxyValue* source{};
	operator CopyOnlyProxyValue() const noexcept;
	operator ProxyCommonReference() const noexcept { return {}; }
};

struct CopyOnlyProxyValue
{
	int value{};
	std::size_t* assignmentCount{};

	CopyOnlyProxyValue() noexcept = default;
	explicit CopyOnlyProxyValue(int initialValue, std::size_t* assignments = nullptr) noexcept
		: value(initialValue), assignmentCount(assignments) {}
	CopyOnlyProxyValue(const CopyOnlyProxyValue&) = default;
	CopyOnlyProxyValue(CopyOnlyProxyValue&&) = delete;
	CopyOnlyProxyValue& operator=(const CopyOnlyProxyValue&) = default;
	CopyOnlyProxyValue& operator=(CopyOnlyProxyReadProxy proxy) noexcept;
	operator ProxyCommonReference() const noexcept { return {}; }
};

inline CopyOnlyProxyReadProxy::operator CopyOnlyProxyValue() const noexcept
{
	return *source;
}

inline CopyOnlyProxyValue& CopyOnlyProxyValue::operator=(CopyOnlyProxyReadProxy proxy) noexcept
{
	value = proxy.source->value;
	if (assignmentCount != nullptr)
		++*assignmentCount;
	return *this;
}

class CopyOnlyProxyRandomAccessIterator
{
public:
	using iterator_category = std::random_access_iterator_tag;
	using iterator_concept = std::random_access_iterator_tag;
	using value_type = CopyOnlyProxyValue;
	using difference_type = std::ptrdiff_t;
	using pointer = const value_type*;
	using reference = CopyOnlyProxyReadProxy;

	pointer data{};
	difference_type index{};

	[[nodiscard]] reference operator*() const noexcept { return { data + index }; }
	[[nodiscard]] reference operator[](difference_type offset) const noexcept { return { data + index + offset }; }
	CopyOnlyProxyRandomAccessIterator& operator++() noexcept { ++index; return *this; }
	CopyOnlyProxyRandomAccessIterator operator++(int) noexcept { auto previous = *this; ++*this; return previous; }
	CopyOnlyProxyRandomAccessIterator& operator--() noexcept { --index; return *this; }
	CopyOnlyProxyRandomAccessIterator operator--(int) noexcept { auto previous = *this; --*this; return previous; }
	CopyOnlyProxyRandomAccessIterator& operator+=(difference_type offset) noexcept { index += offset; return *this; }
	CopyOnlyProxyRandomAccessIterator& operator-=(difference_type offset) noexcept { index -= offset; return *this; }

	friend CopyOnlyProxyRandomAccessIterator operator+(CopyOnlyProxyRandomAccessIterator iterator, difference_type offset) noexcept
	{
		iterator += offset;
		return iterator;
	}
	friend CopyOnlyProxyRandomAccessIterator operator+(difference_type offset, CopyOnlyProxyRandomAccessIterator iterator) noexcept
	{
		iterator += offset;
		return iterator;
	}
	friend CopyOnlyProxyRandomAccessIterator operator-(CopyOnlyProxyRandomAccessIterator iterator, difference_type offset) noexcept
	{
		iterator -= offset;
		return iterator;
	}
	friend difference_type operator-(CopyOnlyProxyRandomAccessIterator left, CopyOnlyProxyRandomAccessIterator right) noexcept
	{
		return left.index - right.index;
	}
	friend bool operator==(CopyOnlyProxyRandomAccessIterator left, CopyOnlyProxyRandomAccessIterator right) noexcept
	{
		return left.index == right.index;
	}
	friend bool operator!=(CopyOnlyProxyRandomAccessIterator left, CopyOnlyProxyRandomAccessIterator right) noexcept
	{
		return !(left == right);
	}
	friend bool operator<(CopyOnlyProxyRandomAccessIterator left, CopyOnlyProxyRandomAccessIterator right) noexcept
	{
		return left.index < right.index;
	}
	friend bool operator>(CopyOnlyProxyRandomAccessIterator left, CopyOnlyProxyRandomAccessIterator right) noexcept
	{
		return right < left;
	}
	friend bool operator<=(CopyOnlyProxyRandomAccessIterator left, CopyOnlyProxyRandomAccessIterator right) noexcept
	{
		return !(right < left);
	}
	friend bool operator>=(CopyOnlyProxyRandomAccessIterator left, CopyOnlyProxyRandomAccessIterator right) noexcept
	{
		return !(left < right);
	}
};

class CopyOnlyProxyInputIterator
{
public:
	using iterator_category = std::input_iterator_tag;
	using iterator_concept = std::input_iterator_tag;
	using value_type = CopyOnlyProxyValue;
	using difference_type = std::ptrdiff_t;
	using pointer = void;
	using reference = CopyOnlyProxyReadProxy;

	const value_type* current{};

	[[nodiscard]] reference operator*() const noexcept { return { current }; }
	CopyOnlyProxyInputIterator& operator++() noexcept { ++current; return *this; }
	CopyOnlyProxyInputIterator operator++(int) noexcept { auto previous = *this; ++*this; return previous; }
	friend bool operator==(CopyOnlyProxyInputIterator left, CopyOnlyProxyInputIterator right) noexcept
	{
		return left.current == right.current;
	}
	friend bool operator!=(CopyOnlyProxyInputIterator left, CopyOnlyProxyInputIterator right) noexcept
	{
		return !(left == right);
	}
};

class CopyOnlyProxyRandomAccessRange
{
public:
	using size_type = std::size_t;

	explicit CopyOnlyProxyRandomAccessRange(size_type count, size_type* assignmentCount = nullptr)
		: values_(std::make_unique<CopyOnlyProxyValue[]>(count)), size_(count)
	{
		for (size_type position = 0; position < count; ++position)
		{
			values_[position].value = static_cast<int>(position);
			values_[position].assignmentCount = assignmentCount;
		}
	}

	[[nodiscard]] CopyOnlyProxyRandomAccessIterator begin() const noexcept { return { values_.get(), 0 }; }
	[[nodiscard]] CopyOnlyProxyRandomAccessIterator end() const noexcept
	{
		return { values_.get(), static_cast<std::ptrdiff_t>(size_) };
	}
	[[nodiscard]] size_type size() const noexcept { return size_; }
	[[nodiscard]] CopyOnlyProxyReadProxy operator[](size_type index) const noexcept
	{
		return { values_.get() + index };
	}

private:
	std::unique_ptr<CopyOnlyProxyValue[]> values_;
	size_type size_{};
};

class CopyOnlyProxyInputRange
{
public:
	using size_type = std::size_t;

	explicit CopyOnlyProxyInputRange(size_type count, size_type* assignmentCount = nullptr)
		: values_(std::make_unique<CopyOnlyProxyValue[]>(count)), size_(count)
	{
		for (size_type position = 0; position < count; ++position)
		{
			values_[position].value = static_cast<int>(position);
			values_[position].assignmentCount = assignmentCount;
		}
	}

	[[nodiscard]] CopyOnlyProxyInputIterator begin() const noexcept { return { values_.get() }; }
	[[nodiscard]] CopyOnlyProxyInputIterator end() const noexcept { return { values_.get() + size_ }; }

private:
	std::unique_ptr<CopyOnlyProxyValue[]> values_;
	size_type size_{};
};

struct ReservoirProxyCommonReference {};
struct ReservoirProxyValue;

struct ReservoirProxyReadProxy
{
	const ReservoirProxyValue* source{};
	operator ReservoirProxyValue() const noexcept;
	operator ReservoirProxyCommonReference() const noexcept { return {}; }
};

struct ReservoirProxyValue
{
	int value{};

	explicit ReservoirProxyValue(int initialValue) noexcept : value(initialValue) {}
	ReservoirProxyValue(const ReservoirProxyValue&) = default;
	ReservoirProxyValue(ReservoirProxyValue&&) noexcept = default;
	ReservoirProxyValue& operator=(const ReservoirProxyValue&) = delete;
	ReservoirProxyValue& operator=(ReservoirProxyValue&&) noexcept = default;
	ReservoirProxyValue& operator=(ReservoirProxyReadProxy proxy) noexcept
	{
		value = proxy.source->value;
		return *this;
	}
	operator ReservoirProxyCommonReference() const noexcept { return {}; }
};

inline ReservoirProxyReadProxy::operator ReservoirProxyValue() const noexcept
{
	return ReservoirProxyValue(source->value);
}

class ReservoirProxyInputIterator
{
public:
	using iterator_category = std::input_iterator_tag;
	using iterator_concept = std::input_iterator_tag;
	using value_type = ReservoirProxyValue;
	using difference_type = std::ptrdiff_t;
	using pointer = void;
	using reference = ReservoirProxyReadProxy;

	const value_type* current{};

	[[nodiscard]] reference operator*() const noexcept { return { current }; }
	ReservoirProxyInputIterator& operator++() noexcept { ++current; return *this; }
	ReservoirProxyInputIterator operator++(int) noexcept
	{
		const ReservoirProxyInputIterator previous = *this;
		++*this;
		return previous;
	}

	friend bool operator==(ReservoirProxyInputIterator left, ReservoirProxyInputIterator right) noexcept
	{
		return left.current == right.current;
	}
	friend bool operator!=(ReservoirProxyInputIterator left, ReservoirProxyInputIterator right) noexcept
	{
		return !(left == right);
	}
};

class ReservoirProxyRange
{
public:
	using size_type = std::size_t;

	[[nodiscard]] ReservoirProxyInputIterator begin() const noexcept { return { values_.data() }; }
	[[nodiscard]] ReservoirProxyInputIterator end() const noexcept { return { values_.data() + values_.size() }; }
	[[nodiscard]] size_type size() const noexcept { return values_.size(); }

private:
	std::array<ReservoirProxyValue, kSizedIndexedValueCount> values_{{
		ReservoirProxyValue{kFirstSizedIndexedValue},
		ReservoirProxyValue{kSecondSizedIndexedValue},
		ReservoirProxyValue{kThirdSizedIndexedValue}}};
};
}
}

namespace SamplingExternalEngineFixtures
{
struct Engine
{
	using result_type = std::uint64_t;

	mutable result_type state{};
	mutable std::size_t callCount{};

	static constexpr result_type min() noexcept
	{
		return (std::numeric_limits<result_type>::min)();
	}

	static constexpr result_type max() noexcept
	{
		return (std::numeric_limits<result_type>::max)();
	}

	result_type operator()() const noexcept
	{
		++callCount;
		return state++;
	}
};
}

#if __cplusplus >= 202002L || (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L)
namespace std
{
template <template <class> class TQual, template <class> class UQual>
struct basic_common_reference<
    RandXTest::SamplingTypeFixtures::ProxySampleReadProxy,
    RandXTest::SamplingTypeFixtures::ProxySampleValue,
    TQual,
    UQual>
{
    using type = RandXTest::SamplingTypeFixtures::ProxyCommonReference;
};

template <template <class> class TQual, template <class> class UQual>
struct basic_common_reference<
    RandXTest::SamplingTypeFixtures::ProxySampleValue,
    RandXTest::SamplingTypeFixtures::ProxySampleReadProxy,
    TQual,
    UQual>
{
    using type = RandXTest::SamplingTypeFixtures::ProxyCommonReference;
};

template <template <class> class TQual, template <class> class UQual>
struct basic_common_reference<
	RandXTest::SamplingTypeFixtures::CopyOnlyProxyReadProxy,
	RandXTest::SamplingTypeFixtures::CopyOnlyProxyValue,
	TQual,
	UQual>
{
	using type = RandXTest::SamplingTypeFixtures::ProxyCommonReference;
};

template <template <class> class TQual, template <class> class UQual>
struct basic_common_reference<
	RandXTest::SamplingTypeFixtures::CopyOnlyProxyValue,
	RandXTest::SamplingTypeFixtures::CopyOnlyProxyReadProxy,
	TQual,
	UQual>
{
	using type = RandXTest::SamplingTypeFixtures::ProxyCommonReference;
};

template <template <class> class TQual, template <class> class UQual>
struct basic_common_reference<
	RandXTest::SamplingTypeFixtures::ReservoirProxyReadProxy,
	RandXTest::SamplingTypeFixtures::ReservoirProxyValue,
	TQual,
	UQual>
{
	using type = RandXTest::SamplingTypeFixtures::ReservoirProxyCommonReference;
};

template <template <class> class TQual, template <class> class UQual>
struct basic_common_reference<
	RandXTest::SamplingTypeFixtures::ReservoirProxyValue,
	RandXTest::SamplingTypeFixtures::ReservoirProxyReadProxy,
	TQual,
	UQual>
{
	using type = RandXTest::SamplingTypeFixtures::ReservoirProxyCommonReference;
};
}
#endif

#endif
