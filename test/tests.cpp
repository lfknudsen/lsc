#define LS_TEST
#include <cstdio>
#include <cstdlib>
#include <fstream>
#ifdef _WIN32
#include <windows.h>
#endif
#include "../ls.cpp"

// Helper to run the lsc executable and capture stdout, cross-platform
static string run_lsc(const string& args) {
#ifdef _WIN32
	string cmd = "cmd /c \"lsc.exe " + args + "\"";
	FILE* pipe = _popen(cmd.c_str(), "r");
#else
	string cmd = "./lsc " + args;
	FILE* pipe = popen(cmd.c_str(), "r");
#endif
	if (!pipe) {
		throw runtime_error("failed to run lsc");
	}
	char buffer[256];
	string output;
	while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
		output += buffer;
	}
#ifdef _WIN32
	_pclose(pipe);
#else
	pclose(pipe);
#endif
	return output;
}

#include "test.hpp"

using namespace test;

// ---------------------------------------------------------------------------
// format_size() tests
// ---------------------------------------------------------------------------

void test_format_size_zero() {
	assert_eq("0  B", format_size(0), "format_size(0)");
}

void test_format_size_bytes() {
	assert_eq("123  B", format_size(123), "format_size(123)");
}

void test_format_size_just_under_kb() {
	assert_eq("1023  B", format_size(1023), "format_size(1023)");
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

void test_format_size_just_over_kb() {
	// Values just over a unit boundary should show a small fractional part
	assert_eq("1.00 KB", format_size(1025), "format_size(1025)");
}

void test_format_size_just_over_mb() {
	// Values just over MB boundary should show small fractional part
	assert_eq("1.00 MB", format_size(1048577), "format_size(1048577)");
}

void test_format_size_beyond_tb_caps_at_tb() {
	// Values beyond TB are still expressed in TB (no PB unit)
	// 1 PB = 1024 TB, so it should show as 1024.00 TB
	assert_eq("1024.00 TB", format_size(1125899906842624ull), "format_size beyond TB");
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

void test_compute_size_multiple_subdirs() {
	// Triggers the multi-threading path (2+ subdirectories)
	fs::path tmp = fs::temp_directory_path() / "lsc_test_multi_sub";
	fs::create_directories(tmp / "sub1");
	fs::create_directories(tmp / "sub2");
	{
		ofstream f(tmp / "sub1" / "a.txt");
		f.write("12345", 5);
	}
	{
		ofstream f(tmp / "sub2" / "b.txt");
		f.write("1234567890", 10);
	}
	assert_eq(15ull, compute_size(tmp.u8string()), "multiple subdirectories size");
	fs::remove_all(tmp);
}

void test_compute_size_skips_symlinks() {
	fs::path tmp = fs::temp_directory_path() / "lsc_test_symlink";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "real.txt");
		f.write("12345", 5);
	}
	{
		ofstream f(tmp / "target.txt");
		f.write("1234567890", 10);
	}
	fs::path link = tmp / "link.txt";
#ifdef _WIN32
#ifndef SYMBOLIC_LINK_FLAG_FILE
#define SYMBOLIC_LINK_FLAG_FILE 0x00000002
#endif
	CreateSymbolicLinkW(link.c_str(), (tmp / "target.txt").c_str(), SYMBOLIC_LINK_FLAG_FILE);
#else
	fs::create_symlink(tmp / "target.txt", link);
#endif
	// compute_size should skip the symlink and only count real files
	assert_eq(15ull, compute_size(tmp.u8string()), "symlink skipped");
	fs::remove_all(tmp);
}

void test_compute_size_deep_nesting() {
	// Verify correctness with deeply nested directories
	fs::path tmp = fs::temp_directory_path() / "lsc_test_deep";
	fs::path deep = tmp;
	for (int i = 0; i < 10; ++i) {
		deep /= "level";
	}
	fs::create_directories(deep);
	{
		ofstream f(deep / "bottom.txt");
		f.write("1234567890", 10);
	}
	assert_eq(10ull, compute_size(tmp.u8string()), "deeply nested directory size");
	fs::remove_all(tmp);
}

void test_compute_size_mixed_files_and_subdirs() {
	// Directory with both files and subdirectories at the same level
	fs::path tmp = fs::temp_directory_path() / "lsc_test_mixed";
	fs::create_directories(tmp / "sub");
	{
		ofstream f(tmp / "root.txt");
		f.write("12345", 5);
	}
	{
		ofstream f(tmp / "sub" / "nested.txt");
		f.write("1234567890", 10);
	}
	assert_eq(15ull, compute_size(tmp.u8string()), "mixed files and subdirs size");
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

void test_print_usage_contains_files_option() {
	ostringstream oss;
	print_usage(oss);
	string output = oss.str();
	assert_true(output.find("-f") != string::npos, "-f option present");
	assert_true(output.find("--files") != string::npos, "--files option present");
}

void test_print_usage_contains_dirs_option() {
	ostringstream oss;
	print_usage(oss);
	string output = oss.str();
	assert_true(output.find("-d") != string::npos, "-d option present");
	assert_true(output.find("--dirs") != string::npos, "--dirs option present");
}

// ---------------------------------------------------------------------------
// --files flag integration tests
// ---------------------------------------------------------------------------

void test_files_flag_shows_only_files() {
	// Create a temporary directory with a file and a subdirectory
	fs::path tmp = fs::temp_directory_path() / "lsc_test_files_flag";
	fs::create_directories(tmp / "subdir");
	{
		ofstream f(tmp / "file.txt");
		f.write("hello", 5);
	}
	string output = run_lsc("--files \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// Output should contain the file but not the directory
	assert_true(output.find("file.txt") != string::npos, "output contains file.txt");
	assert_true(output.find("subdir") == string::npos, "output does not contain subdir");
}

void test_files_flag_short_option() {
	// Same as above but with -f short flag
	fs::path tmp = fs::temp_directory_path() / "lsc_test_f_flag";
	fs::create_directories(tmp / "subdir");
	{
		ofstream f(tmp / "file.txt");
		f.write("hello", 5);
	}
	string output = run_lsc("-f \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	assert_true(output.find("file.txt") != string::npos, "output contains file.txt");
	assert_true(output.find("subdir") == string::npos, "output does not contain subdir");
}

void test_without_files_flag_shows_dirs() {
	// Without --files, directories should appear in output
	fs::path tmp = fs::temp_directory_path() / "lsc_test_no_files_flag";
	fs::create_directories(tmp / "subdir");
	{
		ofstream f(tmp / "file.txt");
		f.write("hello", 5);
	}
	string output = run_lsc("\"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// Output should contain both the file and the directory
	assert_true(output.find("file.txt") != string::npos, "output contains file.txt");
	assert_true(output.find("subdir") != string::npos, "output contains subdir");
}

void test_files_flag_empty_dir() {
	// --files on an empty directory should print "Empty"
	fs::path tmp = fs::temp_directory_path() / "lsc_test_files_empty";
	fs::create_directories(tmp);
	string output = run_lsc("--files \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	assert_true(output.find("Empty") != string::npos, "empty directory with --files prints Empty");
}

// ---------------------------------------------------------------------------
// --dirs flag integration tests
// ---------------------------------------------------------------------------

void test_dirs_flag_shows_only_dirs() {
	// Create a temporary directory with a file and a subdirectory
	fs::path tmp = fs::temp_directory_path() / "lsc_test_dirs_flag";
	fs::create_directories(tmp / "subdir");
	{
		ofstream f(tmp / "file.txt");
		f.write("hello", 5);
	}
	string output = run_lsc("--dirs \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// Output should contain the directory but not the file
	assert_true(output.find("subdir") != string::npos, "output contains subdir");
	assert_true(output.find("file.txt") == string::npos, "output does not contain file.txt");
}

void test_dirs_flag_short_option() {
	// Same as above but with -d short flag
	fs::path tmp = fs::temp_directory_path() / "lsc_test_d_flag";
	fs::create_directories(tmp / "subdir");
	{
		ofstream f(tmp / "file.txt");
		f.write("hello", 5);
	}
	string output = run_lsc("-d \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	assert_true(output.find("subdir") != string::npos, "output contains subdir");
	assert_true(output.find("file.txt") == string::npos, "output does not contain file.txt");
}

void test_without_dirs_flag_shows_files() {
	// Without --dirs, files should appear in output
	fs::path tmp = fs::temp_directory_path() / "lsc_test_no_dirs_flag";
	fs::create_directories(tmp / "subdir");
	{
		ofstream f(tmp / "file.txt");
		f.write("hello", 5);
	}
	string output = run_lsc("\"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// Output should contain both the file and the directory
	assert_true(output.find("file.txt") != string::npos, "output contains file.txt");
	assert_true(output.find("subdir") != string::npos, "output contains subdir");
}

void test_dirs_flag_empty_dir() {
	// --dirs on an empty directory should print "Empty"
	fs::path tmp = fs::temp_directory_path() / "lsc_test_dirs_empty";
	fs::create_directories(tmp);
	string output = run_lsc("--dirs \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	assert_true(output.find("Empty") != string::npos, "empty directory with --dirs prints Empty");
}

// ---------------------------------------------------------------------------
// DirEntry struct tests
// ---------------------------------------------------------------------------

void test_direntry_aggregate_init() {
	DirEntry entry{1024, "test.txt"};
	assert_eq(1024ull, entry.size, "DirEntry size");
	assert_eq("test.txt", entry.name, "DirEntry name");
}

void test_direntry_comparison_operator() {
	DirEntry a{100, "apple.txt"};
	DirEntry b{200, "banana.txt"};
	DirEntry c{50, "cherry.txt"};
	// Comparison is by name, not size
	assert_true(a < b, "apple < banana by name");
	assert_true(b < c, "banana < cherry by name");
	assert_true(!(b < a), "banana not < apple");
	assert_true(!(a < a), "apple not < itself");
}

void test_direntry_sort_order() {
	std::vector<DirEntry> entries = {
		{300, "zebra.txt"},
		{100, "alpha.txt"},
		{200, "mango.txt"}
	};
	std::sort(entries.begin(), entries.end());
	assert_eq("alpha.txt", entries[0].name, "first after sort");
	assert_eq("mango.txt", entries[1].name, "second after sort");
	assert_eq("zebra.txt", entries[2].name, "third after sort");
}

void test_direntry_same_name_not_less() {
	// Two entries with the same name should not be less than each other
	DirEntry a{100, "file.txt"};
	DirEntry b{200, "file.txt"};
	assert_true(!(a < b), "same name not less");
	assert_true(!(b < a), "same name not less (reverse)");
}

// ---------------------------------------------------------------------------
// Sorting integration tests
// ---------------------------------------------------------------------------

void test_sort_size_ascending_default_order() {
	// Without any sort flag, files should appear in alphabetical order
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_alpha";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "charlie.txt");
		f.write("1234567890", 10);
	}
	{
		ofstream f(tmp / "alpha.txt");
		f.write("123456789012345", 15);
	}
	{
		ofstream f(tmp / "bravo.txt");
		f.write("12345", 5);
	}
	string output = run_lsc("-f \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// alpha should appear before bravo, bravo before charlie
	size_t alpha_pos = output.find("alpha.txt");
	size_t bravo_pos = output.find("bravo.txt");
	size_t charlie_pos = output.find("charlie.txt");
	assert_true(alpha_pos != string::npos, "alpha.txt present");
	assert_true(bravo_pos != string::npos, "bravo.txt present");
	assert_true(charlie_pos != string::npos, "charlie.txt present");
	assert_true(alpha_pos < bravo_pos, "alpha before bravo");
	assert_true(bravo_pos < charlie_pos, "bravo before charlie");
}

void test_sort_size_ascending_short_flag() {
	// -s sorts by size ascending (smallest first)
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_size_asc";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "large.txt");
		f.write("123456789012345", 15);
	}
	{
		ofstream f(tmp / "small.txt");
		f.write("123", 3);
	}
	{
		ofstream f(tmp / "medium.txt");
		f.write("1234567890", 10);
	}
	string output = run_lsc("-s -f \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// small (3) should appear before medium (10), medium before large (15)
	size_t small_pos = output.find("small.txt");
	size_t medium_pos = output.find("medium.txt");
	size_t large_pos = output.find("large.txt");
	assert_true(small_pos != string::npos, "small.txt present");
	assert_true(medium_pos != string::npos, "medium.txt present");
	assert_true(large_pos != string::npos, "large.txt present");
	assert_true(small_pos < medium_pos, "small before medium");
	assert_true(medium_pos < large_pos, "medium before large");
}

void test_sort_size_ascending_long_flag() {
	// --sort-size sorts by size ascending (smallest first)
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_size_asc_long";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "big.txt");
		f.write("123456789012345", 15);
	}
	{
		ofstream f(tmp / "tiny.txt");
		f.write("12", 2);
	}
	string output = run_lsc("--sort-size -f \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	size_t tiny_pos = output.find("tiny.txt");
	size_t big_pos = output.find("big.txt");
	assert_true(tiny_pos < big_pos, "tiny before big with --sort-size");
}

void test_sort_size_descending_short_flag() {
	// -S sorts by size descending (largest first)
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_size_desc";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "small.txt");
		f.write("123", 3);
	}
	{
		ofstream f(tmp / "large.txt");
		f.write("123456789012345", 15);
	}
	{
		ofstream f(tmp / "medium.txt");
		f.write("1234567890", 10);
	}
	string output = run_lsc("-S -f \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// large (15) should appear before medium (10), medium before small (3)
	size_t small_pos = output.find("small.txt");
	size_t medium_pos = output.find("medium.txt");
	size_t large_pos = output.find("large.txt");
	assert_true(small_pos != string::npos, "small.txt present");
	assert_true(medium_pos != string::npos, "medium.txt present");
	assert_true(large_pos != string::npos, "large.txt present");
	assert_true(large_pos < medium_pos, "large before medium");
	assert_true(medium_pos < small_pos, "medium before small");
}

void test_sort_size_descending_long_flag() {
	// --sort-size-desc sorts by size descending (largest first)
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_size_desc_long";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "tiny.txt");
		f.write("12", 2);
	}
	{
		ofstream f(tmp / "big.txt");
		f.write("123456789012345", 15);
	}
	string output = run_lsc("--sort-size-desc -f \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	size_t tiny_pos = output.find("tiny.txt");
	size_t big_pos = output.find("big.txt");
	assert_true(big_pos < tiny_pos, "big before tiny with --sort-size-desc");
}

void test_sort_name_descending_short_flag() {
	// -A sorts by name descending (reverse alphabetical)
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_name_desc";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "alpha.txt");
		f.write("12345", 5);
	}
	{
		ofstream f(tmp / "charlie.txt");
		f.write("12345", 5);
	}
	{
		ofstream f(tmp / "bravo.txt");
		f.write("12345", 5);
	}
	string output = run_lsc("-A -f \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// charlie should appear before bravo, bravo before alpha
	size_t alpha_pos = output.find("alpha.txt");
	size_t bravo_pos = output.find("bravo.txt");
	size_t charlie_pos = output.find("charlie.txt");
	assert_true(alpha_pos != string::npos, "alpha.txt present");
	assert_true(bravo_pos != string::npos, "bravo.txt present");
	assert_true(charlie_pos != string::npos, "charlie.txt present");
	assert_true(charlie_pos < bravo_pos, "charlie before bravo");
	assert_true(bravo_pos < alpha_pos, "bravo before alpha");
}

void test_sort_name_descending_long_flag() {
	// --sort-name-desc sorts by name descending (reverse alphabetical)
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_name_desc_long";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "alpha.txt");
		f.write("12345", 5);
	}
	{
		ofstream f(tmp / "zebra.txt");
		f.write("12345", 5);
	}
	string output = run_lsc("--sort-name-desc -f \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	size_t alpha_pos = output.find("alpha.txt");
	size_t zebra_pos = output.find("zebra.txt");
	assert_true(zebra_pos < alpha_pos, "zebra before alpha with --sort-name-desc");
}

void test_sort_size_ascending_with_dirs() {
	// -s should sort directories by size ascending as well
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_size_asc_dir";
	fs::create_directories(tmp / "small_dir");
	fs::create_directories(tmp / "large_dir");
	{
		ofstream f(tmp / "small_dir" / "file.txt");
		f.write("123", 3);
	}
	{
		ofstream f(tmp / "large_dir" / "file.txt");
		f.write("123456789012345", 15);
	}
	string output = run_lsc("-s -d \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// small_dir (3 bytes) should appear before large_dir (15 bytes)
	size_t small_pos = output.find("small_dir");
	size_t large_pos = output.find("large_dir");
	assert_true(small_pos != string::npos, "small_dir present");
	assert_true(large_pos != string::npos, "large_dir present");
	assert_true(small_pos < large_pos, "small_dir before large_dir");
}

void test_sort_size_descending_with_dirs() {
	// -S should sort directories by size descending as well
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_size_desc_dir";
	fs::create_directories(tmp / "small_dir");
	fs::create_directories(tmp / "large_dir");
	{
		ofstream f(tmp / "small_dir" / "file.txt");
		f.write("123", 3);
	}
	{
		ofstream f(tmp / "large_dir" / "file.txt");
		f.write("123456789012345", 15);
	}
	string output = run_lsc("-S -d \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// large_dir (15 bytes) should appear before small_dir (3 bytes)
	size_t small_pos = output.find("small_dir");
	size_t large_pos = output.find("large_dir");
	assert_true(small_pos != string::npos, "small_dir present");
	assert_true(large_pos != string::npos, "large_dir present");
	assert_true(large_pos < small_pos, "large_dir before small_dir");
}

void test_sort_name_descending_with_dirs() {
	// -A should sort directories by name descending as well
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_name_desc_dir";
	fs::create_directories(tmp / "alpha_dir");
	fs::create_directories(tmp / "zebra_dir");
	string output = run_lsc("-A -d \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// zebra_dir should appear before alpha_dir
	size_t alpha_pos = output.find("alpha_dir");
	size_t zebra_pos = output.find("zebra_dir");
	assert_true(zebra_pos < alpha_pos, "zebra_dir before alpha_dir");
}

void test_print_usage_contains_sort_options() {
	// Usage should document all sorting options
	ostringstream oss;
	print_usage(oss);
	string output = oss.str();
	assert_true(output.find("-s") != string::npos, "-s option present in usage");
	assert_true(output.find("-S") != string::npos, "-S option present in usage");
	assert_true(output.find("-A") != string::npos, "-A option present in usage");
	assert_true(output.find("--sort-size") != string::npos, "--sort-size present in usage");
	assert_true(output.find("--sort-size-desc") != string::npos, "--sort-size-desc present in usage");
	assert_true(output.find("--sort-name-desc") != string::npos, "--sort-name-desc present in usage");
}

void test_sort_size_ascending_equal_size() {
	// Files with equal size — order is stable but not guaranteed to be alphabetical
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_size_eq";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "b.txt");
		f.write("12345", 5);
	}
	{
		ofstream f(tmp / "a.txt");
		f.write("12345", 5);
	}
	string output = run_lsc("-s -f \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// Both files should be present
	assert_true(output.find("a.txt") != string::npos, "a.txt present");
	assert_true(output.find("b.txt") != string::npos, "b.txt present");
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
	run("large TB",                []{ test_format_size_large_tb(); });
	run("width consistency",       []{ test_format_size_width_consistency(); });
	run("beyond TB caps at TB",    []{ test_format_size_beyond_tb_caps_at_tb(); });
	run("just over KB",            []{ test_format_size_just_over_kb(); });
	run("just over MB",            []{ test_format_size_just_over_mb(); });

	cout << "\n\033[1mcompute_size()\033[0m\n";
	run("empty directory",      []{ test_compute_size_empty_dir(); });
	run("single file",          []{ test_compute_size_single_file(); });
	run("multiple files",       []{ test_compute_size_multiple_files(); });
	run("nested directories",   []{ test_compute_size_nested_dirs(); });
	run("empty subdirectory",   []{ test_compute_size_empty_subdir(); });
	run("multiple subdirectories", []{ test_compute_size_multiple_subdirs(); });
	run("skips symlinks",          []{ test_compute_size_skips_symlinks(); });
	run("deep nesting",            []{ test_compute_size_deep_nesting(); });
	run("mixed files and subdirs", []{ test_compute_size_mixed_files_and_subdirs(); });

	cout << "\n\033[1mprint_usage()\033[0m\n";
	run("contains usage line", []{ test_print_usage_contains_usage_line(); });
	run("contains help option",[]{ test_print_usage_contains_help_option(); });
	run("contains directory arg",[]{ test_print_usage_contains_directory_arg(); });
	run("contains files option",[]{ test_print_usage_contains_files_option(); });
	run("contains dirs option",[]{ test_print_usage_contains_dirs_option(); });

	cout << "\n\033[1m--files flag\033[0m\n";
	run("shows only files",       []{ test_files_flag_shows_only_files(); });
	run("short -f option",        []{ test_files_flag_short_option(); });
	run("without flag shows dirs",[]{ test_without_files_flag_shows_dirs(); });
	run("empty directory",        []{ test_files_flag_empty_dir(); });

	cout << "\n\033[1m--dirs flag\033[0m\n";
	run("shows only dirs",        []{ test_dirs_flag_shows_only_dirs(); });
	run("short -d option",        []{ test_dirs_flag_short_option(); });
	run("without flag shows files",[]{ test_without_dirs_flag_shows_files(); });
	run("empty directory",        []{ test_dirs_flag_empty_dir(); });

	cout << "\n\033[1mDirEntry\033[0m\n";
	run("aggregate init",       []{ test_direntry_aggregate_init(); });
	run("comparison operator",  []{ test_direntry_comparison_operator(); });
	run("sort order",           []{ test_direntry_sort_order(); });
	run("same name not less",   []{ test_direntry_same_name_not_less(); });

	cout << "\n\033[1mSorting\033[0m\n";
	run("default alphabetical",     []{ test_sort_size_ascending_default_order(); });
	run("size asc -s",              []{ test_sort_size_ascending_short_flag(); });
	run("size asc --sort-size",     []{ test_sort_size_ascending_long_flag(); });
	run("size desc -S",             []{ test_sort_size_descending_short_flag(); });
	run("size desc --sort-size-desc", []{ test_sort_size_descending_long_flag(); });
	run("name desc -A",             []{ test_sort_name_descending_short_flag(); });
	run("name desc --sort-name-desc", []{ test_sort_name_descending_long_flag(); });
	run("size asc with dirs",       []{ test_sort_size_ascending_with_dirs(); });
	run("size desc with dirs",      []{ test_sort_size_descending_with_dirs(); });
	run("name desc with dirs",      []{ test_sort_name_descending_with_dirs(); });
	run("usage sort options",       []{ test_print_usage_contains_sort_options(); });
	run("size asc equal size",      []{ test_sort_size_ascending_equal_size(); });

	cout << "\n\033[1mSummary\033[0m\n";
	cout << "  Passed: " << total_passed << "\n";
	cout << "  Failed: " << total_failed << "\n";
	cout << "  Total:  " << (total_passed + total_failed) << "\n";

	return total_failed > 0 ? 1 : 0;
}
