// thread_safe_queue.h

#ifndef THREAD_SAFE_QUEUE_H
#define THREAD_SAFE_QUEUE_H

#include <queue>
#include <mutex>
#include <condition_variable>

template<typename T>
class ThreadSafeQueue
{
public:
    void push(const T& value) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_queue.push(value);
        m_condVar.notify_one();
    }

    bool tryPop(T& value) {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_queue.empty()) {
            return false;
        }
        value = std::move(m_queue.front());
        m_queue.pop();
        return true;
    }

    void waitAndPop(T& value) {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_condVar.wait(lock, [this] { return !m_queue.empty(); });
        value = std::move(m_queue.front());
        m_queue.pop();
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_queue.empty();
    }

    T front() {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_queue.front();
    }

    void pop() {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_queue.pop();
    }

private:
    std::queue<T> m_queue;
    mutable std::mutex m_mutex;  // `empty` メソッドでもロックが必要なため `mutable` を追加
    std::condition_variable m_condVar;
};

#endif // THREAD_SAFE_QUEUE_H