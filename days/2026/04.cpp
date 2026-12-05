#include <sstream>

#include "shared.h"

using Input = std::string;

static Input input(const std::string_view input) { return std::string{input}; }

static int shortest_repeating(const std::string_view input) {
	for (int repetition = 1; repetition < input.size(); ++repetition) {
		for (int offset = 0; offset < repetition; ++offset) {
			char v = input[offset];
			for (int vi = offset; v == '?' && vi < input.size(); vi += repetition) v = input[vi];
			if (v == '?')
				continue;
			for (int vi = offset; vi < input.size(); vi += repetition)
				if (input[vi] != '?' && input[vi] != v)
					goto did_not_work;
		}
		return repetition;
	did_not_work:
	}
	return input.size();
}

int part_1(const Input &inp) {
	std::string_view input{inp};
	int result = 0;
	while (!input.empty()) result += shortest_repeating(get_line(input));
	return result;
}

int part_2(const Input &inp) {
	std::string_view input{inp};
	std::ostringstream out{};
	while (!input.empty()) out << get_line(input);
	return shortest_repeating(out.str());
}

#include "main.h"
