#include <iostream>
#include <vector>
#include <algorithm>
#include <boost/thread.hpp>
#include <chrono>
#include <random>
#include <iomanip>

using namespace std;
using namespace chrono;

void fillRandom(vector<int>& arr) {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<int> dist(1, 10000);
    for (int i = 0; i < arr.size(); i++) {
        arr[i] = dist(gen);
    }
}

void sortPart(vector<int>& arr, int start, int end) {
    sort(arr.begin() + start, arr.begin() + end);
}

void mergeParts(vector<int>& arr, int num_parts) {
    int size = arr.size();
    int part_size = size / num_parts;

    vector<int> temp(size);

    vector<int> indices(num_parts, 0);

    for (int i = 0; i < size; i++) {
        int min_val = 100000000;
        int min_part = -1;

        for (int p = 0; p < num_parts; p++) {
            int idx = indices[p];
            int part_start = p * part_size;
            int part_end = (p == num_parts - 1) ? size : (p + 1) * part_size;


            if (idx < (part_end - part_start)) {
                int val = arr[part_start + idx];
                if (val < min_val) {
                    min_val = val;
                    min_part = p;
                }
            }
        }

        temp[i] = min_val;
        indices[min_part]++;
    }
    arr = temp;
}

void parallelSort(vector<int>& arr, int num_threads) {
    int size = arr.size();
    int part_size = size / num_threads;

    vector<boost::thread> threads;


    for (int i = 0; i < num_threads; i++) {
        int start = i * part_size;
        int end = (i == num_threads - 1) ? size : (i + 1) * part_size;


        threads.push_back(boost::thread(sortPart, boost::ref(arr), start, end));
    }

    for (int i = 0; i < threads.size(); i++) {
        threads[i].join();
    }

    mergeParts(arr, num_threads);
}

bool is_sorted(vector<int>& arr) {
    for (int i = 1; i < arr.size(); i++) {
        if (arr[i] < arr[i-1]) {
            return false;
        }
    }
    return true;
}


int main() {
    const int size = 1000000;

    vector<int> original(size);
    fillRandom(original);

    cout << "1 thread sort\n";
    vector<int> arr1 = original;

    auto start = high_resolution_clock::now();
    sort(arr1.begin(), arr1.end());
    auto end = high_resolution_clock::now();
    double timeSingle = duration<double>(end - start).count();
    if (is_sorted(arr1)) {
        cout << "sorted)\n";
    }
    else {
        cout << "not sorted(\n";
    }
    cout << "time: " << timeSingle << " seconds\n";

    cout << "\nmulti sort";
    int numOfThreads[] = {2, 4, 8};

    for (int t = 0; t < 3; t++) {
        int num= numOfThreads[t];

        cout << "\nsort " << num << " threads\n";
        vector<int> arr = original;

        start = high_resolution_clock::now();
        parallelSort(arr, num);
        end = high_resolution_clock::now();
        double timeParallel = duration<double>(end - start).count();
        double speedup = timeSingle / timeParallel;

        if (is_sorted(arr)) {
            cout << "sorted)\n";
        }
        else {
            cout << "not sorted(\n";
        }
        cout << "time: " << timeParallel << " seconds\n";
        cout << "speedup: " << speedup << " times\n";
    }

    return 0;
}