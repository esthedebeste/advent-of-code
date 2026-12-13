#include <sstream>
#include "shared.h"

struct Input {
	std::string seed;
	int password_start, password_length;
};

static Input input(std::string_view input) {
	Input result{};
	assert_check(input, "Seed: ");
	result.seed = get_line(input);
	assert_check(input, "Password start: ");
	result.password_start = parse_num_from(input);
	assert_check(input, "\nPassword length: ");
	result.password_length = parse_num_from(input);
	return result;
}

static char get_nth(const Input &input, const uint64_t i) {
	if (i - 1 < input.seed.size())
		return input.seed[i - 1];
	const uint64_t post_seed = i - input.seed.size();
	const uint64_t end_step = std::ceil((-1 + std::sqrt(1 + 8 * post_seed)) / 2);
	const uint64_t end_step_end = 1 + input.seed.size() + end_step * (end_step + 1) / 2;
	const uint64_t end_step_start = end_step_end - end_step;
	const uint64_t go_to = end_step + (end_step - (i - end_step_start)) - 1;
	return get_nth(input, go_to);
}

static void print(const Input &input) {
	for (int step = 0; step < 12; step++) {
		std::cout << "Step " << step << ": \n";
		int step_end = 1 + input.seed.size();
		for (int i = 0; i <= step; ++i) step_end += i;
		const int step_start = step_end - step;
		for (int i = 1; i < step_start; ++i) std::cout << get_nth(input, i);
		std::cout << '\n';
		for (int i = 1; i < step_end; ++i)
			if (i >= step && i <= step - 1 + step)
				std::cout << '^';
			else if (i >= step_start && i <= step_end)
				std::cout << 'v';
			else
				std::cout << ' ';
		std::cout << '\n';
		for (int i = 1; i < step_end; ++i) std::cout << get_nth(input, i);
		std::cout << std::endl;
	}
}

static std::string part_1(const Input &input) {
	// print(input);
	std::ostringstream result{};
	for (int i = 0; i < input.password_length; i++) {
		result << get_nth(input, input.password_start + i);
	}
	return result.str();
}

static std::string part_2(const Input &input) {
	std::ostringstream result{};
	for (uint64_t i = 0; i < input.password_length; i++) {
		result << get_nth(input, 100000000000000 + input.password_start + i);
	}
	return result.str();
}

#include "main.h"
