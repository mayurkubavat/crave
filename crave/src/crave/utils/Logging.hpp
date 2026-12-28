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


#pragma once

#ifdef CRAVE_HAVE_GLOG

#include <glog/logging.h>

#else

#include <atomic>
#include <iostream>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>

namespace crave {
enum severity_e {
  INFO = 0,
  WARNING = 1,
  ERROR = 2,
  FATAL = 3
};

extern std::atomic<int> logging_severity;

namespace detail {
inline std::mutex& log_mutex() {
  static std::mutex* m = new std::mutex();
  return *m;
}

class LogMessage {
 public:
  LogMessage() = default;
  ~LogMessage() {
    std::string msg = stream_.str();
    if (!msg.empty()) {
      std::lock_guard<std::mutex> lock(log_mutex());
      std::cerr << msg << std::endl;
    }
  }
  std::ostream& stream() { return stream_; }

 private:
  std::ostringstream stream_;
};

struct LogMessageVoidify {
  void operator&(std::ostream&) const {}
};
}  // namespace detail
}

#define CRAVE_CHECK(condition) if (!(condition)) throw std::runtime_error("check failed: " #condition)

#ifndef CRAVE_DISABLE_CONVENIENCE_MACROS

#define LogStream(severity) \
  ((severity) < crave::logging_severity.load(std::memory_order_relaxed)) \
      ? (void)0 \
      : crave::detail::LogMessageVoidify() & crave::detail::LogMessage().stream()
#define LOG(severity) \
  ((severity) == crave::FATAL) \
      ? throw std::runtime_error("Execution terminated by LOG(FATAL), log message is lost") \
      : LogStream(severity)

#ifdef CRAVE_ENABLE_LEGACY_CHECK_MACRO
#define CHECK(condition) CRAVE_CHECK(condition)
#endif

#endif

#endif
