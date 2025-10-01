#include "mp3FileWriter.h"
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <future>
#include <map>
#include <iostream>

struct Chunk {
    size_t index;
    size_t size;
    std::vector<uint8_t> data;
};

static void decrypt_chunk(Chunk& chunk, const std::vector<uint8_t>& key_box) {
    for (size_t i = 1; i <= chunk.size; i++) {
        int j = i & 0xff;
        chunk.data[i - 1] ^= key_box[(key_box[j] + key_box[(key_box[j] + j) & 0xff]) & 0xff];
    }
}

class ThreadPool {
public:
    explicit ThreadPool(size_t threads) : stop(false) {
        for (size_t i = 0; i < threads; ++i) {
            workers.emplace_back([this] {
                for (;;) {
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(this->queue_mutex);
                        this->condition.wait(lock, [this] {
                            return this->stop || !this->tasks.empty();
                            });
                        if (this->stop && this->tasks.empty()) return;
                        task = std::move(this->tasks.front());
                        this->tasks.pop();
                    }
                    task();
                }
                });
        }
    }

    template<class F>
    auto enqueue(F&& f) -> std::future<typename std::invoke_result<F>::type> {
        using return_type = typename std::invoke_result<F>::type;

        auto task = std::make_shared<std::packaged_task<return_type()>>(std::forward<F>(f));

        std::future<return_type> res = task->get_future();
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            tasks.emplace([task]() { (*task)(); });
        }
        condition.notify_one();
        return res;
    }

    ~ThreadPool() {
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            stop = true;
        }
        condition.notify_all();
        for (std::thread& worker : workers) worker.join();
    }

private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;

    std::mutex queue_mutex;
    std::condition_variable condition;
    bool stop;
};

void write_to_mp3(std::ifstream& ncm, std::ofstream& mp3, const std::vector<uint8_t>& key_box) {
    ThreadPool pool(std::thread::hardware_concurrency());

    size_t index = 0;
    std::map<size_t, std::future<Chunk>> results;

    while (true) {
        Chunk chunk;
        chunk.index = index++;
        chunk.data.resize(CHUNK_SIZE);

        ncm.read(reinterpret_cast<char*>(chunk.data.data()), CHUNK_SIZE);
        std::streamsize bytesRead = ncm.gcount();
        if (bytesRead <= 0) break;

        chunk.size = static_cast<size_t>(bytesRead);

        results[chunk.index] = pool.enqueue([chunk, &key_box]() mutable {
            decrypt_chunk(chunk, key_box);
            return chunk;
            });
    }

    for (auto& [i, fut] : results) {
        Chunk chunk = fut.get();
        mp3.write(reinterpret_cast<char*>(chunk.data.data()), chunk.size);
    }
}