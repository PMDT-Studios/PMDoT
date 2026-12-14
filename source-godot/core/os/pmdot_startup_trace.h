/**************************************************************************/
/*  pmdot_startup_trace.h                                                 */
/**************************************************************************/
/*  PMDoT Engine - Startup Phase & Memory Telemetry                       */
/**************************************************************************/

#ifndef PMDOT_STARTUP_TRACE_H
#define PMDOT_STARTUP_TRACE_H

class PMDoTStartupTrace {
public:
	static void init();
	static void mark(const char *p_phase);
	static void flush_to_disk();
};

#endif // PMDOT_STARTUP_TRACE_H
