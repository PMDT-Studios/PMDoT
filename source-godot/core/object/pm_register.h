/**************************************************************************/
/*  pm_register.h                                                         */
/**************************************************************************/
/*  PMDoT Engine - C++20 Compile-Time Class Registration (PMDT Studios)   */
/**************************************************************************/

#ifndef PM_REGISTER_H
#define PM_REGISTER_H

#include <concepts>
#include <cstdint>
#include <string_view>

class Object;

namespace pmdot {

/// C++20 compile-time FNV-1a 32-bit hash for zero-overhead class name lookup.
consteval uint32_t fnv1a_32(std::string_view p_str) noexcept {
	uint32_t hash = 2166136261u;
	for (unsigned char c : p_str) {
		hash ^= c;
		hash *= 16777619u;
	}
	return hash;
}

/// Runtime FNV-1a 32-bit hash matching pmdot::fnv1a_32.
constexpr uint32_t fnv1a_32_rt(std::string_view p_str) noexcept {
	uint32_t hash = 2166136261u;
	for (unsigned char c : p_str) {
		hash ^= c;
		hash *= 16777619u;
	}
	return hash;
}

/// Flat compile-time descriptor for PMDoT-native registered classes.
struct PMClassDescriptor {
	const char *name = nullptr;
	uint32_t name_hash = 0;
	bool is_internal = false;
	bool is_abstract = false;
	bool is_virtual = false;
	bool is_runtime = false;
};

template <typename T>
concept PMRegisteredObject = std::derived_from<T, Object>;

template <PMRegisteredObject T>
consteval PMClassDescriptor make_descriptor(
		const char *p_name,
		bool p_internal,
		bool p_abstract,
		bool p_virtual = false,
		bool p_runtime = false) noexcept {
	return PMClassDescriptor{
		p_name,
		fnv1a_32(std::string_view(p_name)),
		p_internal,
		p_abstract,
		p_virtual,
		p_runtime,
	};
}

} // namespace pmdot

#define PMREGISTER_CLASS(m_class)                                                                                           \
	do {                                                                                                                    \
		if (m_class::_class_is_enabled) {                                                                                   \
			[[maybe_unused]] constexpr auto _pm_desc = ::pmdot::make_descriptor<m_class>(#m_class, false, false, false, false); \
			::ClassDB::register_class<m_class>();                                                                           \
		}                                                                                                                   \
	} while (0)

#define PMREGISTER_VIRTUAL_CLASS(m_class)                                                                                  \
	do {                                                                                                                   \
		if (m_class::_class_is_enabled) {                                                                                  \
			[[maybe_unused]] constexpr auto _pm_desc = ::pmdot::make_descriptor<m_class>(#m_class, false, false, true, false); \
			::ClassDB::register_class<m_class>(true);                                                                      \
		}                                                                                                                  \
	} while (0)

#define PMREGISTER_ABSTRACT_CLASS(m_class)                                                                                 \
	do {                                                                                                                   \
		if (m_class::_class_is_enabled) {                                                                                  \
			[[maybe_unused]] constexpr auto _pm_desc = ::pmdot::make_descriptor<m_class>(#m_class, false, true, false, false); \
			::ClassDB::register_abstract_class<m_class>();                                                                 \
		}                                                                                                                  \
	} while (0)

#define PMREGISTER_INTERNAL_CLASS(m_class)                                                                                 \
	do {                                                                                                                   \
		if (m_class::_class_is_enabled) {                                                                                  \
			[[maybe_unused]] constexpr auto _pm_desc = ::pmdot::make_descriptor<m_class>(#m_class, true, false, false, false); \
			::ClassDB::register_internal_class<m_class>();                                                                 \
		}                                                                                                                  \
	} while (0)

#define PMREGISTER_RUNTIME_CLASS(m_class)                                                                                  \
	do {                                                                                                                   \
		if (m_class::_class_is_enabled) {                                                                                  \
			[[maybe_unused]] constexpr auto _pm_desc = ::pmdot::make_descriptor<m_class>(#m_class, false, false, false, true); \
			::ClassDB::register_runtime_class<m_class>();                                                                  \
		}                                                                                                                  \
	} while (0)

#define PMREGISTER_NATIVE_STRUCT(m_class, m_code) \
	::ClassDB::register_native_struct(#m_class, m_code, sizeof(m_class))

#endif // PM_REGISTER_H
