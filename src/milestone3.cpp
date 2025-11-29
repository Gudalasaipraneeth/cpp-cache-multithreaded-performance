/**
 * milestone3.cpp
 * 
 * Benchmark for Cache Manager Application
 */

#include "cache-manager.hpp"
#include "json.hpp"

#include <iostream>
#include <fstream>
#include <string>
#include <chrono>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>
#include <random>
#include <limits>
#include <iomanip>

using json = nlohmann::json;

// Configuration structure
struct Config {
    int testDuration;
    std::string testType;
    int degreeOfParallelism;
    int sleepInterval;
    
    // Ratios for dynamic test
    int ratioGetItem = 0;
    int ratioAdd = 0;
    int ratioContains = 0;
    int ratioRemove = 0;
    int ratioClear = 0;
};

// Statistics for a single method
struct MethodStats {
    long long count = 0;
    double totalTimeMs = 0.0;
    double maxTimeMs = 0.0;
    double minTimeMs = std::numeric_limits<double>::max();

    void record(double timeMs) {
        count++;
        totalTimeMs += timeMs;
        if (timeMs > maxTimeMs) maxTimeMs = timeMs;
        if (timeMs < minTimeMs) minTimeMs = timeMs;
    }
};

// Statistics for a thread
struct ThreadStats {
    MethodStats getItem;
    MethodStats add;
    MethodStats contains;
    MethodStats remove;
    MethodStats clear;
};

// Global output file
std::ofstream _outFile;

// Helper to measure time
template<typename Func>
double measureTimeMs(Func func) {
    auto start = std::chrono::steady_clock::now();
    func();
    auto end = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(end - start).count();
}

void runBenchmark(int threadId, const Config& config, cache::CacheManager<int, int>& cacheManager, ThreadStats& stats) {
    auto startTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::seconds(config.testDuration);
    
    std::mt19937 rng(std::random_device{}() + threadId);
    std::uniform_int_distribution<int> keyDist(1, 1000); // For getItem (mostly preloaded)
    std::uniform_int_distribution<int> newKeyDist(1001, 100000); // For add/remove
    std::uniform_int_distribution<int> allKeyDist(1, 100000); // For contains
    std::uniform_int_distribution<int> ratioDist(0, 99); // For dynamic ratios

    while (std::chrono::steady_clock::now() - startTime < duration) {
        if (config.testType == "static") {
            // Static Ratio Implementation
            // Loop 1 to 9
            for (int i = 1; i <= 9; i++) {
                // 3 getItems
                for (int j = 0; j < 3; j++) {
                    int key = keyDist(rng);
                    double t = measureTimeMs([&]() { cacheManager.getItem(key); });
                    stats.getItem.record(t);
                }

                // 1 add
                {
                    int key = newKeyDist(rng);
                    int val = key;
                    double t = measureTimeMs([&]() { cacheManager.add(key, val); });
                    stats.add.record(t);
                }

                // 3 getItems
                for (int j = 0; j < 3; j++) {
                    int key = keyDist(rng);
                    double t = measureTimeMs([&]() { cacheManager.getItem(key); });
                    stats.getItem.record(t);
                }

                // contains on i=2 or i=8
                if (i == 2 || i == 8) {
                    int key = allKeyDist(rng);
                    double t = measureTimeMs([&]() { cacheManager.contains(key); });
                    stats.contains.record(t);
                }

                // 3 getItems
                for (int j = 0; j < 3; j++) {
                    int key = keyDist(rng);
                    double t = measureTimeMs([&]() { cacheManager.getItem(key); });
                    stats.getItem.record(t);
                }

                // 1 remove
                {
                    int key = newKeyDist(rng);
                    double t = measureTimeMs([&]() { cacheManager.remove(key); });
                    stats.remove.record(t);
                }
            }
        } else {
            // Dynamic Ratio Implementation (Approach 3)
            int r = ratioDist(rng);
            int current = 0;

            if (r < (current += config.ratioGetItem)) {
                int key = keyDist(rng);
                double t = measureTimeMs([&]() { cacheManager.getItem(key); });
                stats.getItem.record(t);
            } else if (r < (current += config.ratioAdd)) {
                int key = newKeyDist(rng);
                int val = key;
                double t = measureTimeMs([&]() { cacheManager.add(key, val); });
                stats.add.record(t);
            } else if (r < (current += config.ratioContains)) {
                int key = allKeyDist(rng);
                double t = measureTimeMs([&]() { cacheManager.contains(key); });
                stats.contains.record(t);
            } else if (r < (current += config.ratioRemove)) {
                int key = newKeyDist(rng);
                double t = measureTimeMs([&]() { cacheManager.remove(key); });
                stats.remove.record(t);
            }
            // Clear is handled separately at the end
        }

        if (config.sleepInterval > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(config.sleepInterval));
        }
    }
}

void printMethodStats(const std::string& name, const MethodStats& stats) {
    std::cout << name << " Calls: " << stats.count << std::endl;
    std::cout << name << " Avg Time: " << (stats.count > 0 ? stats.totalTimeMs / stats.count : 0.0) << " ms" << std::endl;
    std::cout << name << " Max Time: " << stats.maxTimeMs << " ms" << std::endl;
    std::cout << name << " Min Time: " << (stats.minTimeMs == std::numeric_limits<double>::max() ? 0.0 : stats.minTimeMs) << " ms" << std::endl;
    std::cout << "--------------------------------------------------" << std::endl;
    
    if (_outFile.is_open()) {
        _outFile << name << " Calls: " << stats.count << "\n";
        _outFile << name << " Avg Time: " << (stats.count > 0 ? stats.totalTimeMs / stats.count : 0.0) << " ms\n";
        _outFile << name << " Max Time: " << stats.maxTimeMs << " ms\n";
        _outFile << name << " Min Time: " << (stats.minTimeMs == std::numeric_limits<double>::max() ? 0.0 : stats.minTimeMs) << " ms\n";
        _outFile << "--------------------------------------------------\n";
    }
}

int main() {
    // 1. Parse Configuration
    std::ifstream configFile("milestone3_config.json");
    if (!configFile.is_open()) {
        std::cerr << "Error: Could not open milestone3_config.json" << std::endl;
        return 1;
    }

    json j;
    configFile >> j;
    
    Config config;
    try {
        auto& defaults = j["Milestone3"][0]["defaultVariables"][0];
        config.testDuration = defaults.value("testDuration", 60);
        config.testType = defaults.value("testType", "static");
        config.degreeOfParallelism = defaults.value("degreeOfParallelism", 1);
        config.sleepInterval = defaults.value("sleepInterval", 0);
        
        if (defaults.contains("ratioOfMethods") && defaults["ratioOfMethods"].is_array()) {
            auto& ratios = defaults["ratioOfMethods"][0];
            config.ratioGetItem = ratios.value("getItem", 0);
            config.ratioAdd = ratios.value("add", 0);
            config.ratioContains = ratios.value("contains", 0);
            config.ratioRemove = ratios.value("remove", 0);
            config.ratioClear = ratios.value("clear", 0);
        }
        
        // Open output file
        std::string outPath = j["Milestone3"][0]["files"][0].value("outputFile", "generatedOutputFile.txt");
        _outFile.open(outPath);
        
    } catch (const std::exception& e) {
        std::cerr << "Error parsing JSON: " << e.what() << std::endl;
        return 1;
    }

    std::cout << "Starting Benchmark..." << std::endl;
    std::cout << "Duration: " << config.testDuration << "s, Threads: " << config.degreeOfParallelism << ", Type: " << config.testType << std::endl;

    // 2. Initialize Cache Manager
    cache::CacheManager<int, int> cacheManager;

    // 3. Phase 1: Load Cache Manager
    std::cout << "Phase 1: Preloading 1000 items..." << std::endl;
    double loadTime = measureTimeMs([&]() {
        for (int i = 1; i <= 1000; ++i) {
            cacheManager.add(i, i);
        }
    });
    std::cout << "Load Time: " << loadTime << " ms" << std::endl;

    // 4. Phase 2: Benchmark
    std::vector<std::thread> threads;
    std::vector<ThreadStats> allStats(config.degreeOfParallelism);

    auto testStart = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < config.degreeOfParallelism; ++i) {
        threads.emplace_back(runBenchmark, i, config, std::ref(cacheManager), std::ref(allStats[i]));
    }

    for (auto& t : threads) {
        t.join();
    }

    // Clear at the end
    double clearTime = measureTimeMs([&]() {
        cacheManager.clear();
    });

    auto testEnd = std::chrono::high_resolution_clock::now();
    double totalTestTime = std::chrono::duration<double>(testEnd - testStart).count();

    // 5. Aggregate and Output Results
    MethodStats totalGetItem, totalAdd, totalContains, totalRemove, totalClear;
    
    // Add clear stats (single call)
    totalClear.record(clearTime);

    for (const auto& tStats : allStats) {
        // Aggregate getItem
        totalGetItem.count += tStats.getItem.count;
        totalGetItem.totalTimeMs += tStats.getItem.totalTimeMs;
        if (tStats.getItem.maxTimeMs > totalGetItem.maxTimeMs) totalGetItem.maxTimeMs = tStats.getItem.maxTimeMs;
        if (tStats.getItem.minTimeMs < totalGetItem.minTimeMs) totalGetItem.minTimeMs = tStats.getItem.minTimeMs;

        // Aggregate add
        totalAdd.count += tStats.add.count;
        totalAdd.totalTimeMs += tStats.add.totalTimeMs;
        if (tStats.add.maxTimeMs > totalAdd.maxTimeMs) totalAdd.maxTimeMs = tStats.add.maxTimeMs;
        if (tStats.add.minTimeMs < totalAdd.minTimeMs) totalAdd.minTimeMs = tStats.add.minTimeMs;

        // Aggregate contains
        totalContains.count += tStats.contains.count;
        totalContains.totalTimeMs += tStats.contains.totalTimeMs;
        if (tStats.contains.maxTimeMs > totalContains.maxTimeMs) totalContains.maxTimeMs = tStats.contains.maxTimeMs;
        if (tStats.contains.minTimeMs < totalContains.minTimeMs) totalContains.minTimeMs = tStats.contains.minTimeMs;

        // Aggregate remove
        totalRemove.count += tStats.remove.count;
        totalRemove.totalTimeMs += tStats.remove.totalTimeMs;
        if (tStats.remove.maxTimeMs > totalRemove.maxTimeMs) totalRemove.maxTimeMs = tStats.remove.maxTimeMs;
        if (tStats.remove.minTimeMs < totalRemove.minTimeMs) totalRemove.minTimeMs = tStats.remove.minTimeMs;
    }

    long long totalCalls = totalGetItem.count + totalAdd.count + totalContains.count + totalRemove.count + totalClear.count;

    std::cout << "\n--- Benchmark Results ---\n";
    if (_outFile.is_open()) _outFile << "\n--- Benchmark Results ---\n";

    printMethodStats("getItem", totalGetItem);
    printMethodStats("add", totalAdd);
    printMethodStats("contains", totalContains);
    printMethodStats("remove", totalRemove);
    printMethodStats("clear", totalClear);

    std::cout << "Initial Load Time: " << loadTime << " ms" << std::endl;
    std::cout << "Total Component Calls: " << totalCalls << std::endl;
    std::cout << "Total Test Time: " << totalTestTime << " s" << std::endl;

    if (_outFile.is_open()) {
        _outFile << "Initial Load Time: " << loadTime << " ms\n";
        _outFile << "Total Component Calls: " << totalCalls << "\n";
        _outFile << "Total Test Time: " << totalTestTime << " s\n";
        _outFile.close();
    }

    return 0;
}
