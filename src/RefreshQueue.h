#pragma once
#include <atomic>
#include <chrono>

namespace WRF::Mechanics
{
	class RefreshQueue {
		using Time = std::chrono::steady_clock::time_point;
		std::atomic<bool> immediate{};
		std::atomic<Time> draw{ Time::max() };
		std::atomic<Time> load{ Time::max() };

		static bool Take(std::atomic<Time>& deadline, Time now) {
			auto due = deadline.load();
			return due <= now && deadline.compare_exchange_strong(due, Time::max());
		}

	public:
		void Request() { immediate.store(true); }

		void AfterDraw(Time now) {
			auto empty = Time::max();
			draw.compare_exchange_strong(empty, now + std::chrono::milliseconds(150));
		}

		void AfterLoad(Time now) {
			immediate.store(false);
			draw.store(Time::max());
			load.store(now + std::chrono::milliseconds(1500));
		}

		bool Consume(Time now) {
			const bool requested = immediate.exchange(false);
			const bool drawn = Take(draw, now);
			const bool loaded = Take(load, now);
			return requested || drawn || loaded;
		}
	};
}
