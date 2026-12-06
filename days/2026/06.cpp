#include "shared.h"

using light_id = int16_t;

// would love to use std::inplace_vector<light_id, 4> but my compiler doesn't have that yet. this is similar :P
struct Neighbours {
	std::array<light_id, 4> m_storage;
	int m_size = 0;
	[[nodiscard]] int size() const { return m_size; }
	void push_back(const light_id id) {
		assert_assume(m_size < 4);
		m_storage[m_size] = id;
		++m_size;
	}
	const light_id &operator[](const size_t i) const {
		assert_assume(i < m_size);
		return m_storage[i];
	}
	[[nodiscard]] std::array<light_id, 4>::const_iterator begin() const { return m_storage.begin(); }
	[[nodiscard]] std::array<light_id, 4>::const_iterator end() const { return m_storage.begin() + m_size; }
};

struct Input {
	std::vector<light_id> light_field;
	std::vector<Neighbours> lights_link_to;
	int width;
	[[nodiscard]] light_id &at(const int x, const int y) { return light_field[y * width + x]; }
	[[nodiscard]] light_id &at(const pos pos) { return at(pos.x, pos.y); }
	[[nodiscard]] const light_id &at(const int x, const int y) const { return light_field[y * width + x]; }
	[[nodiscard]] const light_id &at(const pos pos) const { return at(pos.x, pos.y); }
};

Input input(std::string_view input) {
	Input result{};
	auto &[light_field, lights_link_to, width] = result;
	int link_count = 0;
	lights_link_to.resize(2027, {});
	while (!input.empty()) {
		const light_id id_from = parse_num<std::make_unsigned_t<light_id>>(read_until(input, '-'));
		do {
			const auto id_to_str = read_until_one_of(input, ",\n");
			const light_id id_to = parse_num<std::make_unsigned_t<light_id>>(id_to_str);
			lights_link_to[id_to].push_back(id_from);
			lights_link_to[id_from].push_back(id_to);
			++link_count;
		} while (!input.empty() && *((&input.front()) - 1) != '\n'); // lol, lmao even
	}
	width = static_cast<int>((std::sqrt(1 + 4 * (1 + link_count / 2)) - 1) / 2);
	light_field.resize(width * width, -1);
	for (const auto &[id, links_to] : lights_link_to | std::views::enumerate) {
		if (links_to.size() == 2) {
			// corner piece! we're defining this to be (0, 0)
			result.at(0, 0) = static_cast<light_id>(id);
			result.at(1, 0) = links_to[0];
			result.at(0, 1) = links_to[1];
			break;
		}
	}
	for (int diagonal_row = 2; diagonal_row < width * 2 - 1; diagonal_row++) {
		// fill in (>0, >0)
		for (pos p{.x = max(1, diagonal_row - width + 1), .y = min(width - 1, diagonal_row - 1)}; p.x < width && p.y > 0; p = p.right().up()) {
			const auto a = result.at(p.up()), b = result.at(p.left());
			const auto set_a = lights_link_to.at(a), set_b = lights_link_to.at(b);
			for (const auto id : set_a) {
				if (id == result.at(p.up().left()))
					continue;
				for (const auto id_b : set_b) {
					if (id != id_b)
						continue;
					result.at(p) = id;
				}
			}
		}
		if (diagonal_row < width) {
			// fill in (x, 0) row
			for (auto p : lights_link_to.at(result.at(diagonal_row - 1, 0)))
				if (p != result.at(diagonal_row - 2, 0) && p != result.at(diagonal_row - 1, 1)) {
					result.at(diagonal_row, 0) = p;
					break;
				}
			// fill in (0, y) row
			for (auto p : lights_link_to.at(result.at(0, diagonal_row - 1)))
				if (p != result.at(0, diagonal_row - 2) && p != result.at(1, diagonal_row - 1)) {
					result.at(0, diagonal_row) = p;
					break;
				}
		}
	}
	return result;
}

static light_id part_1(const Input &input) { return input.at(input.width / 2, input.width / 2); }

static pos rotate(pos p, const int rotations) {
	for (int i = 0; i < rotations; ++i) p = p.rotate_right_90();
	return p;
}

static auto part_2(const Input &input) {
	constexpr pos required_pos_1{.x = 47, .y = 30}, required_pos_2{.x = 29, .y = 59};
	const pos two_from_one = required_pos_2 - required_pos_1;
	pos real_pos_1{.x = -1, .y = -1}, real_pos_2{.x = -1, .y = -1};
	for (int y = 0; y < input.width; y++) {
		for (int x = 0; x < input.width; x++) {
			if (input.at(x, y) == 1)
				real_pos_1 = {.x = x, .y = y};
			else if (input.at(x, y) == 2)
				real_pos_2 = {.x = x, .y = y};
		}
	}
	assert_assume(real_pos_1.x != -1 && real_pos_1.y != -1 && real_pos_2.x != -1 && real_pos_2.y != -1);
	int rotations = -1;
	// real_pos_2 relative to real_pos_1, rotated with rot, needs to equal two_from_one
	for (int rot = 0; rot < 4; rot++)
		if (rotate(real_pos_2 - real_pos_1, rot) == two_from_one)
			rotations = rot;

	for (int y = 0; y < input.width; y++)
		for (int x = 0; x < input.width; x++)
			if (input.at(x, y) == 2026) {
				pos translated = rotate(pos{.x = x, .y = y} - real_pos_1, rotations) + required_pos_1;
				return print_fun{[translated](std::ostream &os) { os << translated.x << ',' << translated.y; }};
			}
	unreachable();
}

#include "main.h"
