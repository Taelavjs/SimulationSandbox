#include <queue>
#include <mutex>
#include <condition_variable>
#include "cppFallingSands-master/src/GameSetup/World/Chunk.hpp"

class MonitorBoundedBuffer {
private:
	std::queue<Chunk*> buffer;
	size_t capacity;
	std::mutex mtx;
	std::condition_variable notFull;
	std::condition_variable notEmpty;

public:
	MonitorBoundedBuffer(size_t cap) : capacity(cap) {
	}

	void produce(Chunk* item) {
		std::unique_lock<std::mutex> lock(mtx);
		// Wait while buffer is full
		notFull.wait(lock, [this] { return buffer.size() < capacity; });
		buffer.push(item);
		notEmpty.notify_one();  // Wake one waiting consumer
	}

	Chunk* consume() {
		std::unique_lock<std::mutex> lock(mtx);
		// Wait while buffer is empty
		notEmpty.wait(lock, [this] { return !buffer.empty(); });
		Chunk* item = buffer.front();
		buffer.pop();
		notFull.notify_one();  // Wake one waiting producer
		return item;
	}
};