#include <chrono>
#include <condition_variable>
#include <iostream>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

struct Event {
    explicit Event(int number) : id(number) {}
    Event(const Event&) = delete;
    Event& operator=(const Event&) = delete;
    const int id;
};

class Monitor {
public:
    void send(std::unique_ptr<Event> event) {
        std::unique_lock<std::mutex> lock(mutex);
        changed.wait(lock, [this] { return !slot; });
        slot = std::move(event);
        std::cout << "Postavshchik: sobytie " << slot->id << " otpravleno" << std::endl;
        lock.unlock();
        changed.notify_one();
    }

    void consume() {
        std::unique_lock<std::mutex> lock(mutex);
        changed.wait(lock, [this] { return slot != nullptr; });
        auto event = std::move(slot);
        std::cout << "Potrebitel: sobytie " << event->id << " obrabotano" << std::endl;
        lock.unlock();
        changed.notify_one();
    }

private:
    std::mutex mutex;
    std::condition_variable changed;
    std::unique_ptr<Event> slot;
};

int main() {
    constexpr int event_count = 5;
    Monitor monitor;
    std::thread producer([&monitor] {
        for (int id = 1; id <= event_count; ++id) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            monitor.send(std::make_unique<Event>(id));
        }
    });

    
    for (int i = 0; i < event_count; ++i) {
        monitor.consume();
    }
    producer.join();
}
