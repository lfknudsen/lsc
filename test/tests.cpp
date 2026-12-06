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
	string cmd = "cmd /c \"x64\\Debug\\lsc.exe " + args + "\"";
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

void test_compute_size_japanese_dirname() {
	fs::path tmp = fs::temp_directory_path() / "「";
	fs::create_directories(tmp / "empty_sub");
	{
		ofstream f(tmp / "fi」le.txt");
		f.write("12345", 5);
	}
	assert_eq(5ull, compute_size(tmp), "dir with japanese name");
	fs::remove_all(tmp);
}

void test_compute_size_latin_dirname() {
	fs::path tmp = fs::temp_directory_path() / "héllo";
	fs::create_directories(tmp / "émpty_sub");
	{
		ofstream f(tmp / "hüm.txt");
		f.write("12345", 5);
	}
	assert_eq(5ull, compute_size(tmp), "dir with non-ASCII name");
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
		ofstream f(tmp / "filé.txt");
		f.write("hello", 5);
	}
	string output = run_lsc("--files \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// Output should contain the file but not the directory
	assert_true(output.find("filé.txt") != string::npos, "output contains filé.txt");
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
	fs::create_directories(tmp / "subédir");
	{
		ofstream f(tmp / "file.txt");
		f.write("hello", 5);
	}
	string output = run_lsc("--dirs \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// Output should contain the directory but not the file
	assert_true(output.find("subédir") != string::npos, "output contains subédir");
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
	DirEntry entry{1024, "test.txt", "2026-11-22 05:00"};
	assert_eq(1024ull, entry.size, "DirEntry size");
	assert_eq("test.txt", entry.name, "DirEntry name");
	assert_eq("2026-11-22 05:00", entry.last_modified, "DirEntry last_modified");
}

void test_direntry_comparison_operator() {
	DirEntry a{100, "apple.txt", "2026-01-01 00:00"};
	DirEntry b{200, "banana.txt", "2026-01-01 00:00"};
	DirEntry c{50, "cherry.txt", "2026-01-01 00:00"};
	// Comparison is by name, not size
	assert_true(a < b, "apple < banana by name");
	assert_true(b < c, "banana < cherry by name");
	assert_true(!(b < a), "banana not < apple");
	assert_true(!(a < a), "apple not < itself");
}

void test_direntry_sort_order() {
	std::vector<DirEntry> entries = {
		{300, "zebra.txt", "2026-01-01 00:00"},
		{100, "alpha.txt", "2026-01-01 00:00"},
		{200, "mango.txt", "2026-01-01 00:00"}
	};
	std::sort(entries.begin(), entries.end());
	assert_eq("alpha.txt", entries[0].name, "first after sort");
	assert_eq("mango.txt", entries[1].name, "second after sort");
	assert_eq("zebra.txt", entries[2].name, "third after sort");
}

void test_direntry_same_name_not_less() {
	// Two entries with the same name should not be less than each other
	DirEntry a{100, "file.txt", "2026-01-01 00:00"};
	DirEntry b{200, "file.txt", "2026-01-01 00:00"};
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
// Argument parsing integration tests
// ---------------------------------------------------------------------------

void test_bundled_short_options_sf() {
	// -sf should be equivalent to -s -f (size ascending + files only)
	fs::path tmp = fs::temp_directory_path() / "lsc_test_bundled_sf";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "large.txt");
		f.write("123456789012345", 15);
	}
	{
		ofstream f(tmp / "small.txt");
		f.write("123", 3);
	}
	string output = run_lsc("-sf \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// small (3) should appear before large (15), and no dirs shown
	size_t small_pos = output.find("small.txt");
	size_t large_pos = output.find("large.txt");
	assert_true(small_pos < large_pos, "small before large with -sf");
}

void test_bundled_short_options_Sd() {
	// -Sd should be equivalent to -S -d (size descending + dirs only)
	fs::path tmp = fs::temp_directory_path() / "lsc_test_bundled_Sd";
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
	string output = run_lsc("-Sd \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// large_dir (15 bytes) should appear before small_dir (3 bytes)
	size_t small_pos = output.find("small_dir");
	size_t large_pos = output.find("large_dir");
	assert_true(large_pos < small_pos, "large_dir before small_dir with -Sd");
}

void test_bundled_short_options_three_flags() {
	// -Sf should combine size descending and files only
	fs::path tmp = fs::temp_directory_path() / "lsc_test_bundled_Sf";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "large.txt");
		f.write("123456789012345", 15);
	}
	{
		ofstream f(tmp / "small.txt");
		f.write("123", 3);
	}
	string output = run_lsc("-Sf \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// large (15) should appear before small (3)
	size_t small_pos = output.find("small.txt");
	size_t large_pos = output.find("large.txt");
	assert_true(large_pos < small_pos, "large before small with -Sf");
}

void test_bundled_short_options_Af() {
	// -Af should combine name descending and files only
	fs::path tmp = fs::temp_directory_path() / "lsc_test_bundled_Af";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "alpha.txt");
		f.write("12345", 5);
	}
	{
		ofstream f(tmp / "zebra.txt");
		f.write("12345", 5);
	}
	string output = run_lsc("-Af \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// zebra should appear before alpha
	size_t alpha_pos = output.find("alpha.txt");
	size_t zebra_pos = output.find("zebra.txt");
	assert_true(zebra_pos < alpha_pos, "zebra before alpha with -Af");
}

void test_bundled_short_options_tfd() {
	// -tfd should combine time ascending, files only, and dirs only
	// Since -f and -d are mutually exclusive in effect, both flags are set
	// but the output shows both files and dirs (neither is filtered out
	// when both are set, as the logic is !files_only for dirs and !dirs_only for files)
	fs::path tmp = fs::temp_directory_path() / "lsc_test_bundled_tfd";
	fs::create_directories(tmp / "subdir");
	{
		ofstream f(tmp / "file.txt");
		f.write("hello", 5);
	}
	string output = run_lsc("-tfd \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// With both -f and -d, neither category is fully hidden
	// (files show when !dirs_only is false, dirs show when !files_only is false)
	// Actually both flags are true, so neither category prints
	// The output should just be the header or "Empty"
	assert_true(output.find("file.txt") == string::npos, "file not shown with -fd");
	assert_true(output.find("subdir") == string::npos, "dir not shown with -fd");
}

void test_end_of_options_marker() {
	// -- should mark end of options; remaining args are treated as paths
	// We test that a directory name starting with - is accepted after --
	// Since we can't easily create a dir starting with -, we verify -- simply
	// doesn't break normal operation
	fs::path tmp = fs::temp_directory_path() / "lsc_test_end_opts";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "file.txt");
		f.write("hello", 5);
	}
	string output = run_lsc("-- -f \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	// After --, -f is treated as a path argument, not a flag
	// So it should fail with "No such file or directory" or similar error
	// rather than filtering to files only
	assert_true(output.find("file.txt") == string::npos, "-f after -- is not a flag");
}

void test_end_of_options_marker_with_valid_path() {
	// -- followed by a valid path should work normally
	fs::path tmp = fs::temp_directory_path() / "lsc_test_end_opts_path";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "file.txt");
		f.write("hello", 5);
	}
	string output = run_lsc("-- \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	assert_true(output.find("file.txt") != string::npos, "file shown after --");
}

void test_unknown_short_option_error() {
	// Unknown short option should print error and usage to stderr
	// We capture combined output to check for the error message
#ifdef _WIN32
	string cmd = "cmd /c \"x64\\Debug\\lsc.exe -x 2>&1\"";
	FILE* pipe = _popen(cmd.c_str(), "r");
#else
	string cmd = "./lsc -x 2>&1";
	FILE* pipe = popen(cmd.c_str(), "r");
#endif
	if (!pipe) throw runtime_error("failed to run lsc");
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
	assert_true(output.find("Unknown option") != string::npos, "unknown option error message");
	assert_true(output.find("-x") != string::npos, "unknown option character reported");
}

void test_mixed_long_and_bundled_short() {
	// Long options and bundled short options can be mixed
	fs::path tmp = fs::temp_directory_path() / "lsc_test_mixed_opts";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "large.txt");
		f.write("123456789012345", 15);
	}
	{
		ofstream f(tmp / "small.txt");
		f.write("123", 3);
	}
	// --sort-size-desc bundled as -S, --files as long flag
	string output = run_lsc("--files -S \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	size_t small_pos = output.find("small.txt");
	size_t large_pos = output.find("large.txt");
	assert_true(large_pos < small_pos, "large before small with mixed flags");
}

void test_single_dash_rejected() {
	// Bare "-" should be rejected as an unknown option
#ifdef _WIN32
	string cmd = "cmd /c \"x64\\Debug\\lsc.exe - 2>&1\"";
	FILE* pipe = _popen(cmd.c_str(), "r");
#else
	string cmd = "./lsc - 2>&1";
	FILE* pipe = popen(cmd.c_str(), "r");
#endif
	if (!pipe) throw runtime_error("failed to run lsc");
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
	assert_true(output.find("Unknown option") != string::npos, "bare dash rejected");
}

// ---------------------------------------------------------------------------
// format_time() tests
// ---------------------------------------------------------------------------

void test_format_time_output_format() {
	// format_time should produce "YYYY-MM-DD HH:MM" format (16 characters)
	auto now = fs::file_time_type::clock::now();
	string formatted = format_time(now);
	assert_true(formatted.length() == 16, "format_time produces 16-char string");
	// Check basic structure: digits, dashes, space, colon
	assert_true(formatted[4] == '-', "dash at position 4");
	assert_true(formatted[7] == '-', "dash at position 7");
	assert_true(formatted[10] == ' ', "space at position 10");
	assert_true(formatted[13] == ':', "colon at position 13");
}

void test_format_time_year_range() {
	// Current year should be in a reasonable range (2024-2030)
	auto now = fs::file_time_type::clock::now();
	string formatted = format_time(now);
	string year = formatted.substr(0, 4);
	int year_int = stoi(year);
	assert_true(year_int >= 2024 && year_int <= 2030, "year is in reasonable range");
}

void test_format_time_month_range() {
	// Month should be 01-12
	auto now = fs::file_time_type::clock::now();
	string formatted = format_time(now);
	string month = formatted.substr(5, 2);
	int month_int = stoi(month);
	assert_true(month_int >= 1 && month_int <= 12, "month is 01-12");
}

void test_format_time_day_range() {
	// Day should be 01-31
	auto now = fs::file_time_type::clock::now();
	string formatted = format_time(now);
	string day = formatted.substr(8, 2);
	int day_int = stoi(day);
	assert_true(day_int >= 1 && day_int <= 31, "day is 01-31");
}

void test_format_time_hour_range() {
	// Hour should be 00-23
	auto now = fs::file_time_type::clock::now();
	string formatted = format_time(now);
	string hour = formatted.substr(11, 2);
	int hour_int = stoi(hour);
	assert_true(hour_int >= 0 && hour_int <= 23, "hour is 00-23");
}

void test_format_time_minute_range() {
	// Minute should be 00-59
	auto now = fs::file_time_type::clock::now();
	string formatted = format_time(now);
	string minute = formatted.substr(14, 2);
	int minute_int = stoi(minute);
	assert_true(minute_int >= 0 && minute_int <= 59, "minute is 00-59");
}

// ---------------------------------------------------------------------------
// Time sorting integration tests
// ---------------------------------------------------------------------------

void test_sort_time_ascending_short_flag() {
	// -t sorts by time ascending (oldest first)
	// Use explicit file times to avoid NTFS time resolution issues
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_time_asc";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "first.txt");
		f.write("12345", 5);
	}
	{
		ofstream f(tmp / "second.txt");
		f.write("12345", 5);
	}
	auto old_time = fs::file_time_type::clock::now() - std::chrono::hours(1);
	auto new_time = fs::file_time_type::clock::now();
	fs::last_write_time(tmp / "first.txt", old_time);
	fs::last_write_time(tmp / "second.txt", new_time);
	string output = run_lsc("-t -f \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	size_t first_pos = output.find("first.txt");
	size_t second_pos = output.find("second.txt");
	assert_true(first_pos != string::npos, "first.txt present");
	assert_true(second_pos != string::npos, "second.txt present");
	assert_true(first_pos < second_pos, "first before second with -t");
}

void test_sort_time_descending_short_flag() {
	// -T sorts by time descending (newest first)
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_time_desc";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "first.txt");
		f.write("12345", 5);
	}
	{
		ofstream f(tmp / "second.txt");
		f.write("12345", 5);
	}
	auto old_time = fs::file_time_type::clock::now() - std::chrono::hours(1);
	auto new_time = fs::file_time_type::clock::now();
	fs::last_write_time(tmp / "first.txt", old_time);
	fs::last_write_time(tmp / "second.txt", new_time);
	string output = run_lsc("-T -f \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	size_t first_pos = output.find("first.txt");
	size_t second_pos = output.find("second.txt");
	assert_true(first_pos != string::npos, "first.txt present");
	assert_true(second_pos != string::npos, "second.txt present");
	assert_true(second_pos < first_pos, "second before first with -T");
}

void test_sort_time_ascending_long_flag() {
	// --sort-time sorts by time ascending (oldest first)
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_time_asc_long";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "old.txt");
		f.write("12345", 5);
	}
	{
		ofstream f(tmp / "new.txt");
		f.write("12345", 5);
	}
	auto old_time = fs::file_time_type::clock::now() - std::chrono::hours(1);
	auto new_time = fs::file_time_type::clock::now();
	fs::last_write_time(tmp / "old.txt", old_time);
	fs::last_write_time(tmp / "new.txt", new_time);
	string output = run_lsc("--sort-time -f \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	size_t old_pos = output.find("old.txt");
	size_t new_pos = output.find("new.txt");
	assert_true(old_pos < new_pos, "old before new with --sort-time");
}

void test_sort_time_descending_long_flag() {
	// --sort-time-desc sorts by time descending (newest first)
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_time_desc_long";
	fs::create_directories(tmp);
	{
		ofstream f(tmp / "old.txt");
		f.write("12345", 5);
	}
	{
		ofstream f(tmp / "new.txt");
		f.write("12345", 5);
	}
	auto old_time = fs::file_time_type::clock::now() - std::chrono::hours(1);
	auto new_time = fs::file_time_type::clock::now();
	fs::last_write_time(tmp / "old.txt", old_time);
	fs::last_write_time(tmp / "new.txt", new_time);
	string output = run_lsc("--sort-time-desc -f \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	size_t old_pos = output.find("old.txt");
	size_t new_pos = output.find("new.txt");
	assert_true(new_pos < old_pos, "new before old with --sort-time-desc");
}

void test_sort_time_with_dirs() {
	// -t should sort directories by time ascending as well
	fs::path tmp = fs::temp_directory_path() / "lsc_test_sort_time_dir";
	fs::create_directories(tmp / "first_dir");
	fs::create_directories(tmp / "second_dir");
	auto old_time = fs::file_time_type::clock::now() - std::chrono::hours(1);
	auto new_time = fs::file_time_type::clock::now();
	fs::last_write_time(tmp / "first_dir", old_time);
	fs::last_write_time(tmp / "second_dir", new_time);
	string output = run_lsc("-t -d \"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	size_t first_pos = output.find("first_dir");
	size_t second_pos = output.find("second_dir");
	assert_true(first_pos < second_pos, "first_dir before second_dir with -t");
}

void test_print_usage_contains_time_sort_options() {
	// Usage should document time sorting options
	ostringstream oss;
	print_usage(oss);
	string output = oss.str();
	assert_true(output.find("-t") != string::npos, "-t option present in usage");
	assert_true(output.find("-T") != string::npos, "-T option present in usage");
	assert_true(output.find("--sort-time") != string::npos, "--sort-time present in usage");
	assert_true(output.find("--sort-time-desc") != string::npos, "--sort-time-desc present in usage");
}

// ---------------------------------------------------------------------------
// Multiple directories tests
// ---------------------------------------------------------------------------

void test_multiple_directory_arguments() {
	// lsc should accept multiple directory paths and list all their contents
	fs::path tmp1 = fs::temp_directory_path() / "lsc_test_multi_dir1";
	fs::path tmp2 = fs::temp_directory_path() / "lsc_test_multi_dir2";
	fs::create_directories(tmp1);
	fs::create_directories(tmp2);
	{
		ofstream f(tmp1 / "file1.txt");
		f.write("hello", 5);
	}
	{
		ofstream f(tmp2 / "file2.txt");
		f.write("world", 5);
	}
	string output = run_lsc("-f \"" + tmp1.u8string() + "\" \"" + tmp2.u8string() + "\"");
	fs::remove_all(tmp1);
	fs::remove_all(tmp2);
	assert_true(output.find("file1.txt") != string::npos, "file1.txt from first dir present");
	assert_true(output.find("file2.txt") != string::npos, "file2.txt from second dir present");
}

// ---------------------------------------------------------------------------
// Error handling tests
// ---------------------------------------------------------------------------

void test_nonexistent_directory_error() {
	// Non-existent directory should print error to stderr
#ifdef _WIN32
	string cmd = "cmd /c \"x64\\Debug\\lsc.exe /nonexistent/path/that/does/not/exist 2>&1\"";
	FILE* pipe = _popen(cmd.c_str(), "r");
#else
	string cmd = "./lsc /nonexistent/path/that/does/not/exist 2>&1";
	FILE* pipe = popen(cmd.c_str(), "r");
#endif
	if (!pipe) throw runtime_error("failed to run lsc");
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
	assert_true(output.find("Error") != string::npos, "error message for non-existent dir");
}

void test_empty_directory_without_flags() {
	// Empty directory without any filter flags should print "Empty"
	fs::path tmp = fs::temp_directory_path() / "lsc_test_empty_no_flag";
	fs::create_directories(tmp);
	string output = run_lsc("\"" + tmp.u8string() + "\"");
	fs::remove_all(tmp);
	assert_true(output.find("Empty") != string::npos, "empty directory prints Empty");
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
	run("subdirectory with wide-char name",   []{ test_compute_size_japanese_dirname(); });
	run("subdirectory with latin-char name",   []{ test_compute_size_latin_dirname(); });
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

	cout << "\n\033[1mArgument parsing\033[0m\n";
	run("bundled -sf",              []{ test_bundled_short_options_sf(); });
	run("bundled -Sd",              []{ test_bundled_short_options_Sd(); });
	run("bundled -Sf",              []{ test_bundled_short_options_three_flags(); });
	run("bundled -Af",              []{ test_bundled_short_options_Af(); });
	run("bundled -tfd",             []{ test_bundled_short_options_tfd(); });
	run("-- end of options",        []{ test_end_of_options_marker(); });
	run("-- with valid path",       []{ test_end_of_options_marker_with_valid_path(); });
	run("unknown short option",     []{ test_unknown_short_option_error(); });
	run("mixed long and short",     []{ test_mixed_long_and_bundled_short(); });
	run("bare dash rejected",       []{ test_single_dash_rejected(); });

	cout << "\n\033[1mformat_time()\033[0m\n";
	run("output format",            []{ test_format_time_output_format(); });
	run("year range",               []{ test_format_time_year_range(); });
	run("month range",              []{ test_format_time_month_range(); });
	run("day range",                []{ test_format_time_day_range(); });
	run("hour range",               []{ test_format_time_hour_range(); });
	run("minute range",             []{ test_format_time_minute_range(); });

	cout << "\n\033[1mTime sorting\033[0m\n";
	run("time asc -t",              []{ test_sort_time_ascending_short_flag(); });
	run("time desc -T",             []{ test_sort_time_descending_short_flag(); });
	run("time asc --sort-time",     []{ test_sort_time_ascending_long_flag(); });
	run("time desc --sort-time-desc", []{ test_sort_time_descending_long_flag(); });
	run("time asc with dirs",       []{ test_sort_time_with_dirs(); });
	run("usage time sort options",  []{ test_print_usage_contains_time_sort_options(); });

	cout << "\n\033[1mMultiple directories\033[0m\n";
	run("two directory arguments",  []{ test_multiple_directory_arguments(); });

	cout << "\n\033[1mError handling\033[0m\n";
	run("non-existent directory",   []{ test_nonexistent_directory_error(); });
	run("empty directory no flags", []{ test_empty_directory_without_flags(); });

	cout << "\n\033[1mSummary\033[0m\n";
	cout << "  Passed: " << total_passed << "\n";
	cout << "  Failed: " << total_failed << "\n";
	cout << "  Total:  " << (total_passed + total_failed) << "\n";

	return total_failed > 0 ? 1 : 0;
}
