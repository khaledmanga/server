#include <cstddef>
#include <condition_variable>
#include <thread>
#include <vector>
#include <queue>
#include <mutex>
#include <functional>

using Task = std::function<void()>;

class ThreadPool {
    private:
        std::vector<std::thread> workers;
        std::queue<std::function<void()>> tasks;
        std::mutex queue_mutex;
        std::condition_variable condition;
        bool stop;

    public:
        ThreadPool(size_t threads);
        ~ThreadPool();

        void enqueue(Task task);
        void worker();
};