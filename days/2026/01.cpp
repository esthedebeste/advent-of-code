#include <unordered_map>

#include "shared.h"

using Input = std::vector<std::pair<uint16_t, uint16_t>>;

static Input input(std::string_view input) {
	std::unordered_map<uint16_t, uint16_t> counts;
	while (input.size() > 1) {
		const auto eol = input.find('\n');
		if (eol == std::string::npos)
			break;
		const auto id_str = input.substr(0, eol);
		input = input.substr(eol + 1);
		auto id = parse_num<uint16_t>(id_str);
		counts[id]++;
	}
	Input sorted{counts.begin(), counts.end()};
	std::ranges::sort(sorted, std::less{}, [](const auto &proj) { return proj.second; });
	return sorted;
}

static uint32_t part_1(const Input &values) {
	return values[values.size() - 1].first * values[values.size() - 2].first * values[values.size() - 3].first;
}
static uint32_t part_2(const Input &values) { return values[0].first * values[1].first * values[2].first; }

#include "main.h"
