#include "shared.h"

using Input = std::vector<uint8_t>;

static Input input(const std::string_view input) {
	return trim(input) | std::views::transform([](const char c) {
					 switch (c) {
					 case 'r':
						 return 0;
					 case 'o':
						 return 1;
					 case 'y':
						 return 2;
					 case 'g':
						 return 3;
					 case 'b':
						 return 4;
					 case 'v':
						 return 5;
					 default:
						 unreachable();
					 }
				 }) |
		std::ranges::to<Input>();
}

static uint32_t part_1(const Input &input) {
	uint32_t distance = 0;
	uint8_t prev = 0;
	for (const auto next : input) {
		if (next > prev)
			distance += next - prev;
		else
			distance += next - prev + 6;
		prev = next;
	}
	return distance;
}

static uint32_t part_2(const Input &input) {
	std::array<int, 6> amount{};
	for (const auto v : input) ++amount[v];
	uint32_t distance = 6 * amount[0];
	uint8_t prev = 0;
	for (const auto next : std::array{5, 4, 3, 2, 1}) {
		if (amount[next] == 0)
			continue;
		if (next > prev)
			distance += next - prev;
		else
			distance += next - prev + 6;
		distance += 6 * (amount[next] - 1);
		prev = next;
	}
	return distance;
}

#include "main.h"
