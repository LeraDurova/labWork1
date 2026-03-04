#include <iostream>
#include <queue>
#include <boost/thread.hpp>
#include <chrono>
#include <atomic>
#include <iomanip>
#include <vector>

using namespace std;
using namespace chrono;


queue<int> unsafe_queue;

queue<int> mutex_queue;
boost::mutex mutex_queue_mtx;

queue<int> atomic_queue;
atomic_flag atomic_queue_lock = ATOMIC_FLAG_INIT;


void atomic_lock_acquire()
{
    while (atomic_queue_lock.test_and_set(memory_order_acquire)) {}
}

void atomic_lock_release()
{
    atomic_queue_lock.clear(memory_order_release);
}

void unsafe_producer(int id, int tasks_count, atomic<int>& total_added)
{
    for (int i = 0; i < tasks_count; i++) {
        unsafe_queue.push(id * 1000 + i);
        total_added++;
    }
}

void mutex_producer(int id, int tasks_count, atomic<int>& total_added)
{
    for (int i = 0; i < tasks_count; i++) {
        {
            boost::lock_guard<boost::mutex> lock(mutex_queue_mtx);
            mutex_queue.push(id * 1000 + i);
        }
        total_added++;
    }
}

void atomic_producer(int id, int tasks_count, atomic<int>& total_added)
{
    for (int i = 0; i < tasks_count; i++) {
        atomic_lock_acquire();
        atomic_queue.push(id * 1000 + i);
        atomic_lock_release();
        total_added++;
    }
}

void unsafe_consumer(int id, atomic<int>& total_processed, atomic<bool>& is_running)
{
    int processed = 0;
    while (is_running.load()) {
        bool had_work = false;
        while (!unsafe_queue.empty()) {
            unsafe_queue.pop();
            processed++;
            had_work = true;
        }
        if (!had_work)
            boost::this_thread::sleep_for(boost::chrono::milliseconds(5));
    }
    total_processed += processed;
}

void mutex_consumer(int id, atomic<int>& total_processed, atomic<bool>& is_running)
{
    int processed = 0;
    while (is_running.load()) {
        bool had_work = false;
        {
            boost::lock_guard<boost::mutex> lock(mutex_queue_mtx);
            while (!mutex_queue.empty()) {
                mutex_queue.pop();
                processed++;
                had_work = true;
            }
        }
        if (!had_work)
            boost::this_thread::sleep_for(boost::chrono::milliseconds(5));
    }
    total_processed += processed;
}

void atomic_consumer(int id, atomic<int>& total_processed, atomic<bool>& is_running)
{
    int processed = 0;
    while (is_running.load()) {
        bool had_work = false;

        atomic_lock_acquire();
        while (!atomic_queue.empty()) {
            atomic_queue.pop();
            processed++;
            had_work = true;
        }
        atomic_lock_release();

        if (!had_work)
            boost::this_thread::sleep_for(boost::chrono::milliseconds(5));
    }
    total_processed += processed;
}


double test_unsafe_queue(int producers_count, int consumers_count, int tasks_per_producer)
{
    cout << "\nno synchronization\n";
    while (!unsafe_queue.empty()) unsafe_queue.pop();

    atomic<int>       total_added(0);
    atomic<int>       total_processed(0);
    atomic<bool>      is_running(true);

    vector<boost::thread> producers;
    vector<boost::thread> consumers;

    auto start_time = high_resolution_clock::now();

    for (int i = 0; i < producers_count; i++)
        producers.push_back(boost::thread(unsafe_producer, i, tasks_per_producer,
                            boost::ref(total_added)));

    for (int i = 0; i < consumers_count; i++)
        consumers.push_back(boost::thread(unsafe_consumer, i,
                            boost::ref(total_processed),
                            boost::ref(is_running)));

    for (auto& t : producers) t.join();
    boost::this_thread::sleep_for(boost::chrono::milliseconds(500));
    is_running = false;
    for (auto& t : consumers) t.join();

    auto end_time = high_resolution_clock::now();
    double time = duration<double>(end_time - start_time).count();

    cout << "  added:     " << total_added.load()     << "\n";
    cout << "  processed: " << total_processed.load() << "\n";
    cout << "  lost:      " << (total_added.load() - total_processed.load()) << "\n";
    cout << "  time:      " << fixed << setprecision(3) << time << " sec\n";
    cout << "\n";

    return time;
}

double test_mutex_queue(int producers_count, int consumers_count, int tasks_per_producer)
{
    cout << "\nmutex\n";
    while (!mutex_queue.empty()) mutex_queue.pop();

    atomic<int>       total_added(0);
    atomic<int>       total_processed(0);
    atomic<bool>      is_running(true);

    vector<boost::thread> producers;
    vector<boost::thread> consumers;

    auto start_time = high_resolution_clock::now();

    for (int i = 0; i < producers_count; i++)
        producers.push_back(boost::thread(mutex_producer, i, tasks_per_producer,
                            boost::ref(total_added)));

    for (int i = 0; i < consumers_count; i++)
        consumers.push_back(boost::thread(mutex_consumer, i,
                            boost::ref(total_processed),
                            boost::ref(is_running)));

    for (auto& t : producers) t.join();
    boost::this_thread::sleep_for(boost::chrono::milliseconds(500));
    is_running = false;
    for (auto& t : consumers) t.join();

    auto end_time = high_resolution_clock::now();
    double time = duration<double>(end_time - start_time).count();

    cout << "  added:     " << total_added.load()     << "\n";
    cout << "  processed: " << total_processed.load() << "\n";
    if (total_added.load() == total_processed.load())
        cout << "  result:    OK\n";
    else
        cout << "  result:    ERROR, lost "
             << (total_added.load() - total_processed.load()) << "\n";
    cout << "  time:      " << fixed << setprecision(3) << time << " sec\n";
    cout << "\n";

    return time;
}

double test_atomic_queue(int producers_count, int consumers_count, int tasks_per_producer)
{
    cout << "\natomic\n";
    while (!atomic_queue.empty()) atomic_queue.pop();
    atomic_queue_lock.clear();

    atomic<int>       total_added(0);
    atomic<int>       total_processed(0);
    atomic<bool>      is_running(true);

    vector<boost::thread> producers;
    vector<boost::thread> consumers;

    auto start_time = high_resolution_clock::now();

    for (int i = 0; i < producers_count; i++)
        producers.push_back(boost::thread(atomic_producer, i, tasks_per_producer,
                            boost::ref(total_added)));

    for (int i = 0; i < consumers_count; i++)
        consumers.push_back(boost::thread(atomic_consumer, i,
                            boost::ref(total_processed),
                            boost::ref(is_running)));

    for (auto& t : producers) t.join();
    boost::this_thread::sleep_for(boost::chrono::milliseconds(500));
    is_running = false;
    for (auto& t : consumers) t.join();

    auto end_time = high_resolution_clock::now();
    double time = duration<double>(end_time - start_time).count();

    cout << "  added:     " << total_added.load()     << "\n";
    cout << "  processed: " << total_processed.load() << "\n";
    if (total_added.load() == total_processed.load())
        cout << "  result:    OK\n";
    else
        cout << "  result:    ERROR, lost "
             << (total_added.load() - total_processed.load()) << "\n";
    cout << "  time:      " << fixed << setprecision(3) << time << " sec\n";
    cout << "\n";

    return time;
}
int main()
{
    int scenas[][2] = {
        {2, 1},
        {4, 4},
        {16, 8}
    };
    int num = 3;
    const int tasksPerProd = 50000;

    cout << "\n";
    cout << "tasks per prod: " << tasksPerProd << "\n";

    for (int s = 0; s < num; s++)
    {
        int producers = scenas[s][0];
        int consumers = scenas[s][1];

        cout << "\n\n";
        cout << "  producers: " << producers
             << " | consumers: " << consumers
             << " | total: " << producers * tasksPerProd << "\n";

        test_mutex_queue (producers, consumers, tasksPerProd);
        test_atomic_queue(producers, consumers, tasksPerProd);
        // test_unsafe_queue(producers, consumers, tasksPerProd);
    }

    return 0;
}
