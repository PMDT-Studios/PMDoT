#ifndef PMDOT_VSCODE_ASYNC_HELPER_H
#define PMDOT_VSCODE_ASYNC_HELPER_H

#ifdef TOOLS_ENABLED

#include "core/object/message_queue.h"
#include "core/object/worker_thread_pool.h"
#include "core/os/memory.h"
#include "core/variant/callable.h"

#include <cstdint>
#include <functional>
#include <utility>

namespace VSCodeAsync {

class MainThreadLambdaCallable : public CallableCustom {
	std::function<void()> fn;

	static bool _compare_equal(const CallableCustom *p_a, const CallableCustom *p_b) {
		return p_a == p_b;
	}

	static bool _compare_less(const CallableCustom *p_a, const CallableCustom *p_b) {
		return p_a < p_b;
	}

public:
	explicit MainThreadLambdaCallable(std::function<void()> p_fn) : fn(std::move(p_fn)) {}

	virtual uint32_t hash() const override {
		return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(this) & 0xFFFFFFFFu);
	}

	virtual String get_as_text() const override {
		return "PMDoTVSCodeMainThreadTask";
	}

	virtual CompareEqualFunc get_compare_equal_func() const override {
		return &_compare_equal;
	}

	virtual CompareLessFunc get_compare_less_func() const override {
		return &_compare_less;
	}

	virtual bool is_valid() const override {
		return true;
	}

	virtual ObjectID get_object() const override {
		return ObjectID();
	}

	virtual void call(const Variant **p_arguments, int p_argcount, Variant &r_return_value, Callable::CallError &r_call_error) const override {
		r_call_error.error = Callable::CallError::CALL_OK;
		r_return_value = Variant();
		if (fn) {
			fn();
		}
	}
};

struct WorkerTaskPayload {
	std::function<void()> work;
};

inline void _worker_task_entry(void *p_userdata) {
	WorkerTaskPayload *payload = static_cast<WorkerTaskPayload *>(p_userdata);
	if (payload->work) {
		payload->work();
	}
	memdelete(payload);
}

inline void post_to_main_thread(std::function<void()> p_fn) {
	CallQueue *mq = MessageQueue::get_main_singleton();
	if (mq && p_fn) {
		mq->push_callable(Callable(memnew(MainThreadLambdaCallable(std::move(p_fn)))));
	}
}

inline void run_async(std::function<void()> p_work, const String &p_description = String()) {
	WorkerThreadPool *pool = WorkerThreadPool::get_singleton();
	if (pool) {
		WorkerTaskPayload *payload = memnew(WorkerTaskPayload{ std::move(p_work) });
		pool->add_native_task(&_worker_task_entry, payload, false, p_description);
	} else if (p_work) {
		p_work();
	}
}

} // namespace VSCodeAsync

#endif // TOOLS_ENABLED

#endif // PMDOT_VSCODE_ASYNC_HELPER_H
