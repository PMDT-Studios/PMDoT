/**************************************************************************/
/*  pmdot_startup_trace.cpp                                               */
/**************************************************************************/
/*  PMDoT Engine - Startup Phase & Memory Telemetry                       */
/**************************************************************************/

#include "pmdot_startup_trace.h"

#include "core/config/engine.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/os/mutex.h"
#include "core/os/os.h"
#include "core/templates/local_vector.h"

#include <chrono>

namespace {

struct PhaseEntry {
	String phase;
	double elapsed_ms = 0.0;
	double delta_ms = 0.0;
	uint64_t static_mem_bytes = 0;
};

Mutex trace_mutex;
bool trace_initialized = false;
bool trace_flushed = false;
uint64_t start_ticks_usec = 0;
std::chrono::steady_clock::time_point start_time;
std::chrono::steady_clock::time_point last_time;
LocalVector<PhaseEntry> trace_phases;

} // namespace

void PMDoTStartupTrace::init() {
	MutexLock lock(trace_mutex);
	if (trace_initialized) {
		return;
	}

	start_time = std::chrono::steady_clock::now();
	last_time = start_time;
	if (OS::get_singleton()) {
		start_ticks_usec = OS::get_singleton()->get_ticks_usec();
	}
	trace_phases.clear();
	trace_flushed = false;
	trace_initialized = true;
}

void PMDoTStartupTrace::mark(const char *p_phase) {
	if (!p_phase) {
		return;
	}

	MutexLock lock(trace_mutex);
	const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
	if (!trace_initialized) {
		start_time = now;
		last_time = now;
		if (OS::get_singleton()) {
			start_ticks_usec = OS::get_singleton()->get_ticks_usec();
		}
		trace_initialized = true;
	}

	const double elapsed_ms = std::chrono::duration<double, std::milli>(now - start_time).count();
	const double delta_ms = std::chrono::duration<double, std::milli>(now - last_time).count();
	last_time = now;

	const uint64_t static_mem_bytes = OS::get_singleton() ? OS::get_singleton()->get_static_memory_usage() : 0;

	PhaseEntry entry;
	entry.phase = String::utf8(p_phase);
	entry.elapsed_ms = elapsed_ms;
	entry.delta_ms = delta_ms;
	entry.static_mem_bytes = static_mem_bytes;
	trace_phases.push_back(entry);
}

void PMDoTStartupTrace::flush_to_disk() {
	MutexLock lock(trace_mutex);
	if (trace_flushed) {
		return;
	}
	trace_flushed = true;

	if (!OS::get_singleton() || !FileAccess::get_create_func(FileAccess::ACCESS_USERDATA)) {
		return;
	}

	if (!DirAccess::dir_exists_absolute("user://logs")) {
		Error dir_err = DirAccess::make_dir_recursive_absolute("user://logs");
		if (dir_err != OK && dir_err != ERR_ALREADY_EXISTS) {
			WARN_PRINT("PMDoTStartupTrace: Could not create 'user://logs' directory.");
			return;
		}
	}

	const double total_ms = trace_phases.is_empty()
			? (trace_initialized ? std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start_time).count() : 0.0)
			: trace_phases[trace_phases.size() - 1].elapsed_ms;
	const bool is_editor = Engine::get_singleton() ? Engine::get_singleton()->is_editor_hint() : false;
	const bool is_project_manager = Engine::get_singleton() ? Engine::get_singleton()->is_project_manager_hint() : false;

	Dictionary root;
	root["total_ms"] = total_ms;
	root["is_editor"] = is_editor;
	root["is_project_manager"] = is_project_manager;
	root["start_ticks_usec"] = start_ticks_usec;

	Array phases_array;
	for (uint32_t i = 0; i < trace_phases.size(); i++) {
		const PhaseEntry &entry = trace_phases[i];
		Dictionary phase_dict;
		phase_dict["phase"] = entry.phase;
		phase_dict["elapsed_ms"] = entry.elapsed_ms;
		phase_dict["delta_ms"] = entry.delta_ms;
		phase_dict["static_mem_bytes"] = entry.static_mem_bytes;
		phases_array.push_back(phase_dict);
	}
	root["phases"] = phases_array;

	const String json_text = JSON::stringify(root, "\t", false);

	Ref<FileAccess> f = FileAccess::open("user://logs/startup_trace.json", FileAccess::WRITE);
	if (f.is_null()) {
		WARN_PRINT("PMDoTStartupTrace: Could not write 'user://logs/startup_trace.json'.");
		return;
	}
	f->store_string(json_text);
	f->store_8('\n');
}
