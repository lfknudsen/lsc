#pragma once

#include <cassert>
#include <cstdint>
#include <functional>
#include <iostream>
#include <string>
#include <sstream>
#include <vector>

namespace test {

struct Result {
	int passed;
	int failed;
};

static inline Result run_test(const std::string& name, const std::function<void()>& fn) {
	try {
		fn();
		std::cout << "  \033[32mPASS\033[0m " << name << "\n";
		return {1, 0};
	}
	catch (const std::exception& e) {
		std::cout << "  \033[31mFAIL\033[0m " << name << ": " << e.what() << "\n";
		return {0, 1};
	}
}

static inline void assert_eq(const std::string& expected, const std::string& actual, const std::string& msg = "") {
	if (expected != actual) {
		std::string error = msg + (msg.empty() ? "" : ": ") + "expected '" + expected + "', got '" + actual + "'";
		throw std::runtime_error(error);
	}
}

static inline void assert_eq(uintmax_t expected, uintmax_t actual, const std::string& msg = "") {
	if (expected != actual) {
		std::string error = msg + (msg.empty() ? "" : ": ") + "expected " + std::to_string(expected) + ", got " + std::to_string(actual);
		throw std::runtime_error(error);
	}
}

static inline void assert_eq(int expected, int actual, const std::string& msg = "") {
	if (expected != actual) {
		std::string error = msg + (msg.empty() ? "" : ": ") + "expected " + std::to_string(expected) + ", got " + std::to_string(actual);
		throw std::runtime_error(error);
	}
}

static inline void assert_true(bool condition, const std::string& msg = "") {
	if (!condition) {
		throw std::runtime_error(msg);
	}
}

} // namespace test
