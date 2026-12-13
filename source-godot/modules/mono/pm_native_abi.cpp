/**************************************************************************/
/*  pm_native_abi.cpp                                                     */
/**************************************************************************/
/*  PMDoT Engine - Flat C ABI for PMDotSharp, NativeAOT & Rust (PMDT)     */
/**************************************************************************/

#include "pm_native_abi.h"

#include "core/object/class_db.h"
#include "core/object/pm_register.h"

#include <string_view>

extern "C" {

uint32_t pmdot_abi_get_version() {
	return PMDOT_ABI_VERSION;
}

uint32_t pmdot_abi_hash_name(const char *p_name) {
	if (!p_name) {
		return 0u;
	}
	return ::pmdot::fnv1a_32_rt(std::string_view(p_name));
}

uint8_t pmdot_abi_class_exists(const char *p_name) {
	if (!p_name || !p_name[0]) {
		return 0u;
	}
	return ClassDB::class_exists(StringName(p_name)) ? 1u : 0u;
}

uint32_t pmdot_abi_get_registered_class_count() {
	List<StringName> classes;
	ClassDB::get_class_list(&classes);
	return static_cast<uint32_t>(classes.size());
}

static const PMDoTAbiTable s_pmdot_abi_table = {
	PMDOT_ABI_VERSION,
	static_cast<uint32_t>(sizeof(PMDoTAbiTable)),
	&pmdot_abi_hash_name,
	&pmdot_abi_class_exists,
	&pmdot_abi_get_registered_class_count,
};

const PMDoTAbiTable *pmdot_abi_get_table() {
	return &s_pmdot_abi_table;
}

} // extern "C"
