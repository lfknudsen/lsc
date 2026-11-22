#define LS_TEST
#include <fstream>
#ifdef _WIN32
#include <windows.h>
#endif
#include "../ls.cpp"

#include "test.h"

using namespace test;

// ---------------------------------------------------------------------------
// format_size() tests
// ---------------------------------------------------------------------------

void test_format_size_zero() {
	assert_eq("0 B", format_size(0), "format_size(0)");
}

void test_format_size_bytes() {
	assert_eq("123 B", format_size(123), "format_size(123)");
}

void test_format_size_just_under_kb() {
	assert_eq("1023 B", format_size(1023), "format_size(1023)");
}

void test_format_size_exact_kb() {
	assert_eq("1.00 KB", format_size(1024), "format_size(1024)");
}

void test_format_size_fractional_kb() {
	assert_eq("1.50 KB", format_size(1536), "format_size(1536)");
}

void test_format_size_exact_mb() {
	assert_eq("1.00 MB", format_size(1048576), "format_size(1048576)");
}

void test_format_size_fractional_mb() {
	assert_eq("1.50 MB", format_size(1572864), "format_size(1572864)");
}

void test_format_size_exact_gb() {
	assert_eq("1.00 GB", format_size(1073741824ull), "format_size(1073741824)");
}

void test_format_size_exact_tb() {
	assert_eq("1.00 TB", format_size(1099511627776ull), "format_size(1099511627776)");
}

void test_format_size_large_tb() {
	assert_eq("2.50 TB", format_size(2748779069440ull), "format_size(2748779069440)");
}

void test_format_size_width_consistency() {
	// All formatted strings should have consistent width for alignment
	string bytes_str = format_size(984);
	string kb_str    = format_size(1024);
	string mb_str    = format_size(1048576);
	// Each should be a reasonable length (not excessively long)
	assert_true(bytes_str.length() <= 10, "byte format width");
	assert_true(kb_str.length() <= 10, "kb format width");
	assert_true(mb_str.length() <= 10, "mb format width");
}

// ---------------------------------------------------------------------------
// compute_size() tests
// ---------------------------------------------------------------------------

void test_compute_size_empty_dir() {
	fs::path tmp = fs::temp_directory_path() / "lsc_test_empty";
	fs::create_directories(tmp);
	assert_eq(0ull, compute_size(tmp.u8string()), "empty directory size");
	fs::remove_all(tmp);
}

void test_compute_size_single_file() {
	fs::path tmp = fs::temp_directory_path() / "lsc_test_single";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "test.txt");
		f.write("1234567890", 10);
	}
	assert_eq(10ull, compute_size(tmp.u8string()), "single file size");
	fs::remove_all(tmp);
}

void test_compute_size_multiple_files() {
	fs::path tmp = fs::temp_directory_path() / "lsc_test_multi";
	fs::create_directories(tmp);
	{
		ofstream f1(tmp / "a.txt");
		f1.write("12345", 5);
	}
	{
		ofstream f2(tmp / "b.txt");
		f2.write("123456789012345", 15);
	}
	assert_eq(20ull, compute_size(tmp.u8string()), "multiple files size");
	fs::remove_all(tmp);
}

void test_compute_size_nested_dirs() {
	fs::path tmp = fs::temp_directory_path() / "lsc_test_nested";
	fs::create_directories(tmp / "sub" / "deep");
	{
		ofstream f(tmp / "root.txt");
		f.write("12345", 5);
	}
	{
		ofstream f(tmp / "sub" / "nested.txt");
		f.write("1234567890", 10);
	}
	{
		ofstream f(tmp / "sub" / "deep" / "deep.txt");
		f.write("123456789012345", 15);
	}
	assert_eq(30ull, compute_size(tmp.u8string()), "nested directory size");
	fs::remove_all(tmp);
}

void test_compute_size_empty_subdir() {
	fs::path tmp = fs::temp_directory_path() / "lsc_test_empty_sub";
	fs::create_directories(tmp / "empty_sub");
	{
		ofstream f(tmp / "file.txt");
		f.write("12345", 5);
	}
	assert_eq(5ull, compute_size(tmp.u8string()), "dir with empty subdir");
	fs::remove_all(tmp);
}

// ---------------------------------------------------------------------------
// print_usage() tests
// ---------------------------------------------------------------------------

void test_print_usage_contains_usage_line() {
	ostringstream oss;
	print_usage(oss);
	string output = oss.str();
	assert_true(output.find("Usage:") != string::npos, "usage line present");
}

void test_print_usage_contains_help_option() {
	ostringstream oss;
	print_usage(oss);
	string output = oss.str();
	assert_true(output.find("-h") != string::npos, "-h option present");
	assert_true(output.find("--help") != string::npos, "--help option present");
}

void test_print_usage_contains_directory_arg() {
	ostringstream oss;
	print_usage(oss);
	string output = oss.str();
	assert_true(output.find("DIRECTORY") != string::npos, "DIRECTORY argument present");
}

// ---------------------------------------------------------------------------
// DirEntry struct tests
// ---------------------------------------------------------------------------

void test_direntry_aggregate_init() {
	DirEntry entry{1024, "test.txt"};
	assert_eq(1024ull, entry.size, "DirEntry size");
	assert_eq("test.txt", entry.name, "DirEntry name");
}

// ---------------------------------------------------------------------------
// Test runner
// ---------------------------------------------------------------------------

int main() {
#ifdef _WIN32
	SetConsoleOutputCP(65001);
	HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD mode;
	if (GetConsoleMode(hOut, &mode)) {
		mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
		SetConsoleMode(hOut, mode);
	}
#endif

	int total_passed = 0;
	int total_failed = 0;

	auto run = [&](const string& name, const function<void()>& fn) {
		Result r = run_test(name, fn);
		total_passed += r.passed;
		total_failed += r.failed;
	};

	cout << "\033[1mformat_size()\033[0m\n";
	run("zero bytes",        []{ test_format_size_zero(); });
	run("small bytes",       []{ test_format_size_bytes(); });
	run("just under KB",     []{ test_format_size_just_under_kb(); });
	run("exact KB",          []{ test_format_size_exact_kb(); });
	run("fractional KB",     []{ test_format_size_fractional_kb(); });
	run("exact MB",          []{ test_format_size_exact_mb(); });
	run("fractional MB",     []{ test_format_size_fractional_mb(); });
	run("exact GB",          []{ test_format_size_exact_gb(); });
	run("exact TB",          []{ test_format_size_exact_tb(); });
	run("large TB",          []{ test_format_size_large_tb(); });
	run("width consistency", []{ test_format_size_width_consistency(); });

	cout << "\n\033[1mcompute_size()\033[0m\n";
	run("empty directory",   []{ test_compute_size_empty_dir(); });
	run("single file",       []{ test_compute_size_single_file(); });
	run("multiple files",    []{ test_compute_size_multiple_files(); });
	run("nested directories",[]{ test_compute_size_nested_dirs(); });
	run("empty subdirectory",[]{ test_compute_size_empty_subdir(); });

	cout << "\n\033[1mprint_usage()\033[0m\n";
	run("contains usage line", []{ test_print_usage_contains_usage_line(); });
	run("contains help option",[]{ test_print_usage_contains_help_option(); });
	run("contains directory arg",[]{ test_print_usage_contains_directory_arg(); });

	cout << "\n\033[1mDirEntry\033[0m\n";
	run("aggregate init",    []{ test_direntry_aggregate_init(); });

	cout << "\n\033[1mSummary\033[0m\n";
	cout << "  Passed: " << total_passed << "\n";
	cout << "  Failed: " << total_failed << "\n";
	cout << "  Total:  " << (total_passed + total_failed) << "\n";

	return total_failed > 0 ? 1 : 0;
}
