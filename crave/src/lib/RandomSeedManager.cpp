//****************************************************************************************
//	MIT License
//****************************************************************************************
//	Copyright (c) 2012-2020 University of Bremen, Germany. 
//  	Copyright (c) 2015-2020 DFKI GmbH Bremen, Germany.
//  	Copyright (c) 2020 Johannes Kepler University Linz, Austria.
//
//	Permission is hereby granted, free of charge, to any person obtaining a copy
//	of this software and associated documentation files (the "Software"), to deal
//	in the Software without restriction, including without limitation the rights
//	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
//	copies of the Software, and to permit persons to whom the Software is
//	furnished to do so, subject to the following conditions:
//
//	The above copyright notice and this permission notice shall be included in all
//	copies or substantial portions of the Software.
//
//	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
//	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
//	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
//	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
//	SOFTWARE.
//****************************************************************************************

#include "../crave/RandomSeedManager.hpp"
#include <atomic>
#include <functional>

namespace {
std::atomic<RandomSeedManager::ProcessNameProvider> g_process_name_provider{nullptr};
}  // namespace

void RandomSeedManager::set_process_name_provider(ProcessNameProvider fn) {
  g_process_name_provider.store(fn, std::memory_order_release);
}

std::recursive_mutex& RandomSeedManager::mutex() {
  static std::recursive_mutex* rng_mutex = new std::recursive_mutex();
  return *rng_mutex;
}

RandomSeedManager::RandomSeedManager(unsigned int seed) : default_rng_(seed), seed_(seed) {}

RandomSeedManager::~RandomSeedManager() {
  std::lock_guard<std::recursive_mutex> lock(mutex());
  for(random_map_t::value_type & entry : randomMap_) { delete entry.second; }
}

void RandomSeedManager::set_global_seed(unsigned int s) {
  std::lock_guard<std::recursive_mutex> lock(mutex());
  seed_ = s;
  default_rng_.seed(s);
}

unsigned int RandomSeedManager::get_seed() {
  std::lock_guard<std::recursive_mutex> lock(mutex());
  return seed_;
}

std::mt19937* RandomSeedManager::get() {
  ProcessNameProvider fn = g_process_name_provider.load(std::memory_order_acquire);
  if (!fn) return &default_rng_;
  const char* pname = fn();
  if (!pname || !*pname) return &default_rng_;
  std::lock_guard<std::recursive_mutex> lock(mutex());
  static std::hash<std::string> string_hash;
  auto it = randomMap_.find(pname);
  if (it != randomMap_.end()) {
    return it->second;
  }
  std::mt19937* rnd = new std::mt19937(seed_ + 19937 * string_hash(pname));
  randomMap_.insert(std::make_pair(std::string(pname), rnd));
  return rnd;
}

namespace crave {
namespace {
thread_local std::mt19937* tls_active_rng = nullptr;
}  // namespace

std::mt19937* active_rng() { return tls_active_rng; }
void set_active_rng(std::mt19937* g) { tls_active_rng = g; }
}  // namespace crave
