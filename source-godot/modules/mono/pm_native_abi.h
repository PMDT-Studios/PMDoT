/**************************************************************************/
/*  pm_native_abi.h                                                       */
/**************************************************************************/
/*  PMDoT Engine - Flat C ABI for PMDotSharp, NativeAOT & Rust (PMDT)     */
/**************************************************************************/

#ifndef PM_NATIVE_ABI_H
#define PM_NATIVE_ABI_H

#include <cstdint>
#include <type_traits>

extern "C" {

enum : uint32_t {
	PMDOT_ABI_VERSION = 0x00010000u,
};

/// Blittable flat dispatch table shared across C++20, .NET NativeAOT, and Rust FFI.
struct PMDoTAbiTable {
	uint32_t abi_version;
	uint32_t struct_size;
	uint32_t (*hash_name)(const char *p_name);
	uint8_t (*class_exists)(const char *p_name);
	uint32_t (*get_registered_class_count)();
};

static_assert(std::is_standard_layout_v<PMDoTAbiTable>, "PMDoTAbiTable must be standard-layout for C ABI");
static_assert(std::is_trivially_copyable_v<PMDoTAbiTable>, "PMDoTAbiTable must be trivially copyable for NativeAOT/Rust");

uint32_t pmdot_abi_get_version();
uint32_t pmdot_abi_hash_name(const char *p_name);
uint8_t pmdot_abi_class_exists(const char *p_name);
uint32_t pmdot_abi_get_registered_class_count();
const PMDoTAbiTable *pmdot_abi_get_table();

} // extern "C"

#endif // PM_NATIVE_ABI_H
