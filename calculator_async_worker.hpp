#pragma once
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>
#include <functional>
#include <vector>
#include <string>
#include "calculator_driver.hpp"

class AsyncCalculatorWorker {
private:
    std::vector<std::thread> workers;
    std::queue<std::pair<std::string, std::promise<RuntimeNumeric>>> task_queue;
    std::mutex queue_mutex;
    std::condition_variable cv;
    bool stop_requested = false;
    calcdriver thread_local_calculator;

    void worker_loop() {
        while (true) {
            std::pair<std::string, std::promise<RuntimeNumeric>> task;
            {
                std::unique_lock<std::mutex> lock(this->queue_mutex);
                this->cv.wait(lock, [this] { return this->stop_requested || !this->task_queue.empty(); });
                if (this->stop_requested && this->task_queue.empty()) return;
                task = std::move(this->task_queue.front());
                this->task_queue.pop();
            }
            try {
                RuntimeNumeric output = thread_local_calculator.evaluate(task.first);
                task.second.set_value(output);
            } catch (...) {
                task.second.set_exception(std::current_exception());
            }
        }
    }

public:
    explicit AsyncCalculatorWorker(size_t threads = 4) {
        workers.reserve(threads);
        for (size_t i = 0; i < threads; ++i) {
            workers.emplace_back(&AsyncCalculatorWorker::worker_loop, this);
        }
    }

    ~AsyncCalculatorWorker() {
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            stop_requested = true;
        }
        cv.notify_all();
        for (std::thread &worker : workers) {
            if (worker.joinable()) worker.join();
        }
    }

    void register_macro(const std::string& signature, const std::string& body_expr) {
        std::unique_lock<std::mutex> lock(queue_mutex);
        thread_local_calculator.register_macro(signature, body_expr);
    }

    std::future<RuntimeNumeric> enqueue_calculation(std::string expression) {
        std::promise<RuntimeNumeric> task_promise;
        std::future<RuntimeNumeric> task_future = task_promise.get_future();
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            if (stop_requested) throw std::runtime_error("Shutdown in progress");
            task_queue.emplace(std::move(expression), std::move(task_promise));
        }
        cv.notify_one();
        return task_future;
    }
};
