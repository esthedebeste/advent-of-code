#define default_pos_t uint8_t

#include "shared.h"
using posm_t = pos::member_type;

struct Input {
	std::vector<pos> hash_vec{};
	std::string input;
	posm_t width, height;
	[[nodiscard]] bool at(const int x, const int y) const { return input[x + y * (width + 1)] == '#'; }
};

static Input input(std::string_view input) {
	Input result{};
	result.input = input;
	result.width = result.input.find('\n');
	result.height = (result.input.size() + 1) / (result.width + 1);
	for (int y = 0; y < result.height; ++y)
		for (int x = 0; x < result.width; ++x)
			if (result.at(x, y))
				result.hash_vec.emplace_back(x, y);
	return result;
}

static int part_1(const Input &input) {
	int total = 0;
	for (int ai = 0; ai < input.hash_vec.size(); ++ai) {
		const auto &a = input.hash_vec[ai];
		for (int bi = ai + 1; bi < input.hash_vec.size(); ++bi) {
			const auto &b = input.hash_vec[bi];
			if (b.y != a.y)
				break;
			const posm_t width = b.x - a.x;
			const pos_t c{.x = a.x, .y = static_cast<posm_t>(a.y + width)};
			const pos_t d{.x = b.x, .y = static_cast<posm_t>(b.y + width)};
			if (c.y < input.height && input.at(c.x, c.y) && input.at(d.x, d.y))
				++total;
		}
	}
	return total;
}

static int part_2(const Input &input) {
	int total = 0;
	for (int ai = 0; ai < input.hash_vec.size(); ++ai) {
		const auto &[ax, ay] = input.hash_vec[ai];
		for (int bi = ai + 1; bi < input.hash_vec.size(); ++bi) {
			const auto &[bx, by] = input.hash_vec[bi];
			assert_assume(by < ay);
			if (bx <= ax /* || by < ay */)
				continue;
			const int8_t xoff = bx - ax, yoff = by - ay;
			const uint8_t cx = ax - yoff, cy = ay + xoff, dx = ax - yoff + xoff, dy = ay + xoff + yoff;
			if (cy < input.height && cx < input.width && input.at(cx, cy) //
					&& dy < input.height && dx < input.width && input.at(dx, dy))
				++total;
		}
	}
	return total;
}

#include "main.h"
