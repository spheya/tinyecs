#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <new>
#include <span>
#include <type_traits>
#include <utility>

#include "meta.hpp"

namespace tinyecs {

	template<typename T, size_t N>
	class small_vector {
	public:
		using value_type = T;
		using size_type = size_t;
		using iterator = T*;
		using const_iterator = const T*;
		constexpr static size_type local_storage_size = N;
		static_assert(alignof(T) <= alignof(std::max_align_t), "small_vector does not support types with weird alignments");

		small_vector() noexcept;
		template<typename It>
		small_vector(It begin, size_type size);
		small_vector(std::initializer_list<T> values);
		small_vector(const small_vector<T, N>& other);
		small_vector<T, N>& operator=(const small_vector<T, N>& other);
		small_vector(small_vector<T, N>&& other) noexcept;
		small_vector<T, N>& operator=(small_vector<T, N>&& other) noexcept;
		~small_vector();

		[[nodiscard]] size_type size() const noexcept;
		[[nodiscard]] size_type capacity() const noexcept;
		[[nodiscard]] bool empty() const noexcept;

		[[nodiscard]] T* data() noexcept;
		[[nodiscard]] const T* data() const noexcept;

		[[nodiscard]] iterator begin() noexcept;
		[[nodiscard]] const_iterator begin() const noexcept;
		[[nodiscard]] iterator end() noexcept;
		[[nodiscard]] const_iterator end() const noexcept;

		[[nodiscard]] T& front() noexcept;
		[[nodiscard]] const T& front() const noexcept;
		[[nodiscard]] T& back() noexcept;
		[[nodiscard]] const T& back() const noexcept;

		template<typename... Args>
		void emplace_back(Args&&... args);
		void push_back(const T& value);
		void pop_back();

		void erase(iterator it);
		void erase(iterator begin, iterator end);

		void reserve(size_type capacity);
		void resize(size_type size);
		void clear();

		[[nodiscard]] T& operator[](size_type idx) noexcept;
		[[nodiscard]] const T& operator[](size_type idx) const noexcept;

		[[nodiscard]] bool operator==(const small_vector<T, N>& other) const noexcept;
		[[nodiscard]] bool operator!=(const small_vector<T, N>& other) const noexcept;

		[[nodiscard]] operator std::span<const T>() const noexcept;
		[[nodiscard]] operator std::span<T>() noexcept;

	private:
		void destroy();
		[[nodiscard]] T* local_storage() noexcept;
		[[nodiscard]] const T* local_storage() const noexcept;

		T* m_data;
		size_type m_size = 0;
		size_type m_capacity = N;
		alignas(alignof(T)) char m_local_storage[sizeof(T) * N];
	};

	// NOLINTBEGIN(cppcoreguidelines-pro-type-member-init)
	template<typename T, size_t N>
	inline small_vector<T, N>::small_vector() noexcept : m_data(local_storage()) {}

	template<typename T, size_t N>
	inline small_vector<T, N>::small_vector(std::initializer_list<T> values) : small_vector(values.begin(), values.size()) {}

	template<typename T, size_t N>
	template<typename It>
	inline small_vector<T, N>::small_vector(It begin, size_type size) : m_size(size), m_capacity(size) {
		if(size <= N) {
			m_data = local_storage();
			m_capacity = N;
		} else {
			m_data = static_cast<T*>(malloc(size * sizeof(T)));
			if(m_data == nullptr) TINYECS_BAD_ALLOC;
		}
		std::uninitialized_copy(begin, begin + typename std::iterator_traits<It>::difference_type(size), m_data);
	}

	template<typename T, size_t N>
	inline small_vector<T, N>::small_vector(const small_vector<T, N>& other) : m_size(other.m_size), m_capacity(other.m_capacity) {
		if(other.m_data == other.local_storage()) {
			m_data = local_storage();
		} else {
			m_data = static_cast<T*>(malloc(other.m_capacity * sizeof(T)));
			if(m_data == nullptr) TINYECS_BAD_ALLOC;
		}

		std::uninitialized_copy_n(other.m_data, other.m_size, m_data);
	}

	template<typename T, size_t N>
	inline small_vector<T, N>& small_vector<T, N>::operator=(const small_vector<T, N>& other) {
		if(this == &other) return *this;
		destroy();

		m_size = other.m_size;
		m_capacity = other.m_capacity;

		if(other.m_data == other.local_storage()) {
			m_data = local_storage();
		} else {
			m_data = static_cast<T*>(malloc(other.m_capacity * sizeof(T)));
			if(m_data == nullptr) TINYECS_BAD_ALLOC;
		}

		std::uninitialized_copy_n(other.m_data, other.m_size, m_data);
		return *this;
	}

	template<typename T, size_t N>
	inline small_vector<T, N>::small_vector(small_vector<T, N>&& other) noexcept :
	    m_data(other.m_data), m_size(other.m_size), m_capacity(other.m_capacity) {
		if(other.m_data == other.local_storage()) {
			TINYECS_ASSUME(other.m_size <= N);
			m_data = local_storage();
			std::uninitialized_move_n(other.m_data, other.m_size, m_data);
			std::destroy_n(other.m_data, other.m_size);
		}

		other.m_data = other.local_storage();
		other.m_size = 0;
		other.m_capacity = N;
	}

	template<typename T, size_t N>
	inline small_vector<T, N>& small_vector<T, N>::operator=(small_vector<T, N>&& other) noexcept {
		if(this == &other) return *this;
		destroy();

		m_data = other.m_data;
		m_size = other.m_size;
		m_capacity = other.m_capacity;

		if(other.m_data == other.local_storage()) {
			TINYECS_ASSUME(other.m_size <= N);
			m_data = local_storage();
			std::uninitialized_move_n(other.m_data, other.m_size, m_data);
			std::destroy_n(other.m_data, other.m_size);
		}

		other.m_data = other.local_storage();
		other.m_size = 0;
		other.m_capacity = N;

		return *this;
	}

	template<typename T, size_t N>
	inline small_vector<T, N>::~small_vector() {
		destroy();
	}
	// NOLINTEND(cppcoreguidelines-pro-type-member-init)

	template<typename T, size_t N>
	inline void small_vector<T, N>::destroy() {
		std::destroy_n(m_data, m_size);
		if(m_data != local_storage()) free(reinterpret_cast<void*>(m_data));
	}

	template<typename T, size_t N>
	inline T* small_vector<T, N>::local_storage() noexcept {
		return reinterpret_cast<T*>(m_local_storage);
	}

	template<typename T, size_t N>
	inline const T* small_vector<T, N>::local_storage() const noexcept {
		return reinterpret_cast<const T*>(m_local_storage);
	}

	template<typename T, size_t N>
	inline small_vector<T, N>::size_type small_vector<T, N>::size() const noexcept {
		return m_size;
	}

	template<typename T, size_t N>
	inline small_vector<T, N>::size_type small_vector<T, N>::capacity() const noexcept {
		return m_capacity;
	}

	template<typename T, size_t N>
	inline bool small_vector<T, N>::empty() const noexcept {
		return m_size == 0;
	}

	template<typename T, size_t N>
	inline T* small_vector<T, N>::data() noexcept {
		return m_data;
	}

	template<typename T, size_t N>
	inline const T* small_vector<T, N>::data() const noexcept {
		return m_data;
	}

	template<typename T, size_t N>
	inline typename small_vector<T, N>::iterator small_vector<T, N>::begin() noexcept {
		return m_data;
	}

	template<typename T, size_t N>
	inline typename small_vector<T, N>::const_iterator small_vector<T, N>::begin() const noexcept {
		return m_data;
	}

	template<typename T, size_t N>
	inline typename small_vector<T, N>::iterator small_vector<T, N>::end() noexcept {
		return m_data + m_size;
	}

	template<typename T, size_t N>
	inline typename small_vector<T, N>::const_iterator small_vector<T, N>::end() const noexcept {
		return m_data + m_size;
	}

	template<typename T, size_t N>
	inline T& small_vector<T, N>::front() noexcept {
		TINYECS_ASSUME(m_size != 0);
		return *m_data;
	}

	template<typename T, size_t N>
	inline const T& small_vector<T, N>::front() const noexcept {
		TINYECS_ASSUME(m_size != 0);
		return *m_data;
	}

	template<typename T, size_t N>
	inline T& small_vector<T, N>::back() noexcept {
		TINYECS_ASSUME(m_size != 0);
		return *(m_data + m_size - 1);
	}

	template<typename T, size_t N>
	inline const T& small_vector<T, N>::back() const noexcept {
		TINYECS_ASSUME(m_size != 0);
		return *(m_data + m_size - 1);
	}

	template<typename T, size_t N>
	template<typename... Args>
	inline void small_vector<T, N>::emplace_back(Args&&... args) {
		if(m_size == m_capacity) reserve(2 * m_capacity);
		std::construct_at(m_data + m_size, std::forward<Args>(args)...);
		++m_size;
	}

	template<typename T, size_t N>
	inline void small_vector<T, N>::push_back(const T& value) {
		if(m_size == m_capacity) reserve(2 * m_capacity);
		std::construct_at(m_data + m_size, value);
		++m_size;
	}

	template<typename T, size_t N>
	inline void small_vector<T, N>::pop_back() {
		TINYECS_ASSUME(m_size != 0);
		std::destroy_at(m_data + m_size - 1);
		--m_size;
	}

	template<typename T, size_t N>
	inline void small_vector<T, N>::erase(iterator it) {
		if(it == m_data + (m_size - 1)) {
			pop_back();
		} else {
			std::shift_left(it, m_data + m_size, 1);
			--m_size;
		}
	}

	template<typename T, size_t N>
	inline void small_vector<T, N>::erase(iterator begin, iterator end) {
		std::shift_left(begin, m_data + m_size, end - begin);
		m_size -= end - begin;
	}

	template<typename T, size_t N>
	inline void small_vector<T, N>::reserve(size_type capacity) {
		if(capacity <= m_capacity) return;
		TINYECS_ASSUME(capacity > N);

		if constexpr(std::is_trivially_copyable_v<T>) {
			if(m_data == local_storage()) {
				m_data = static_cast<T*>(malloc(capacity * sizeof(T)));
				if(m_data == nullptr) TINYECS_BAD_ALLOC;
				std::uninitialized_copy_n(local_storage(), m_size, m_data);
			} else {
				// realloc is not great if the size is not close to the capacity, but I don't think that case happens a lot
				void* newData = realloc(reinterpret_cast<void*>(m_data), capacity * sizeof(T));
				if(newData == nullptr) TINYECS_BAD_ALLOC;
				m_data = static_cast<T*>(newData);
			}
		} else {
			T* newData = static_cast<T*>(malloc(capacity * sizeof(T)));
			if(newData == nullptr) TINYECS_BAD_ALLOC;
			std::uninitialized_move_n(m_data, m_size, newData);
			std::destroy_n(m_data, m_size);
			if(m_data != local_storage()) free(reinterpret_cast<void*>(m_data));
			m_data = newData;
		}
		m_capacity = capacity;
	}

	template<typename T, size_t N>
	inline void small_vector<T, N>::resize(size_type size) {
		if(size > m_size) {
			if(size > m_capacity) reserve(size);
			std::uninitialized_value_construct_n(m_data + m_size, size - m_size);
		} else if(size < m_size) {
			std::destroy_n(m_data + size, m_size - size);
		}
		m_size = size;
	}

	template<typename T, size_t N>
	inline void small_vector<T, N>::clear() {
		std::destroy_n(m_data, m_size);
		m_size = 0;
	}

	template<typename T, size_t N>
	inline T& small_vector<T, N>::operator[](size_type idx) noexcept {
		TINYECS_ASSUME(m_size != 0);
		TINYECS_ASSUME(m_size > idx);
		return m_data[idx];
	}

	template<typename T, size_t N>
	inline const T& small_vector<T, N>::operator[](size_type idx) const noexcept {
		TINYECS_ASSUME(m_size != 0);
		TINYECS_ASSUME(m_size > idx);
		return m_data[idx];
	}

	template<typename T, size_t N>
	inline bool small_vector<T, N>::operator==(const small_vector<T, N>& other) const noexcept {
		if(m_size != other.m_size) return false;
		for(size_type i = 0; i < m_size; ++i)
			if(m_data[i] != other.m_data[i]) return false;
		return true;
	}

	template<typename T, size_t N>
	inline bool small_vector<T, N>::operator!=(const small_vector<T, N>& other) const noexcept {
		return !(*this == other);
	}

	template<typename T, size_t N>
	inline small_vector<T, N>::operator std::span<const T>() const noexcept {
		return std::span<const T>(begin(), end());
	}

	template<typename T, size_t N>
	inline small_vector<T, N>::operator std::span<T>() noexcept {
		return std::span<const T>(begin(), end());
	}

} // namespace tinyecs
