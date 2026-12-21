#pragma once
#include <chrono>

namespace WRF::Mechanics
{
	class NoticeGate {
	public:
		bool Begin(std::chrono::steady_clock::time_point now) {
			const bool notify = now >= next;
			next = now + std::chrono::seconds(2);
			return notify;
		}
	private:
		std::chrono::steady_clock::time_point next{};
	};
}
