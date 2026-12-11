#include <armadillo>
#include <unordered_set>

#include "shared.h"
#include "variant.h"


using locid = uint64_t;
static locid to_locid(const std::string_view id) {
	assert_assume(!id.empty() && id.size() <= 6);
	constexpr locid initial_result = static_cast<locid>(0xff) << 40 | static_cast<locid>(0xff) << 32 | static_cast<locid>(0xff) << 24 |
		static_cast<locid>(0xff) << 16 | static_cast<locid>(0xff) << 8 | static_cast<locid>(0xff);
	locid result = initial_result;
	switch (id.size()) {
	default:
		unreachable();
	case 6:
		result ^= static_cast<locid>(0xff & ~id[5]) << 40;
	case 5:
		result ^= static_cast<locid>(0xff & ~id[4]) << 32;
	case 4:
		result ^= static_cast<locid>(0xff & ~id[3]) << 24;
	case 3:
		result ^= static_cast<locid>(0xff & ~id[2]) << 16;
	case 2:
		result ^= static_cast<locid>(0xff & ~id[1]) << 8;
	case 1:
		result ^= static_cast<locid>(0xff & ~id[0]) << 0;
	}
	return result;
}
static locid operator""_locid(const char *s, const size_t n) { return to_locid(std::string_view{s, n}); }
static std::string to_str(const locid id) {
	return std::string{static_cast<char>(id >> 40), static_cast<char>(id >> 32), static_cast<char>(id >> 24),
										 static_cast<char>(id >> 16), static_cast<char>(id >> 8),	 static_cast<char>(id)};
}
static std::array<char, 6> to_chararray(const locid id) {
	return std::array{static_cast<char>(id >> 40), static_cast<char>(id >> 32), static_cast<char>(id >> 24),
										static_cast<char>(id >> 16), static_cast<char>(id >> 8),	static_cast<char>(id)};
}

using xy = int;
struct At {
	pos_t<xy> pos;
};
struct Offset {
	locid from;
	pos_t<xy> offset;
};
// x is between a and b
struct Between {
	locid a, b;
};


using Equation = utils::variant<At, Offset, Between>;

static std::ostream &operator<<(std::ostream &os, const Equation &location) {
	if (auto at = location.get_if<At>()) {
		os << " at " << at->pos;
	} else if (auto offset = location.get_if<Offset>()) {
		os << " offset " << offset->offset << " from " << to_str(offset->from);
	} else if (auto between = location.get_if<Between>()) {
		os << " between " << to_str(between->a) << " and " << to_str(between->b);
	}
	return os;
}
using Input = std::vector<std::pair<locid, Equation>>;

static std::vector<locid> all_locations(const std::vector<std::pair<locid, Equation>> &input_vec) {
	std::unordered_set<locid> locs{};
	for (auto &[lid, equation] : input_vec) {
		locs.emplace(lid);
		if (auto offset = equation.get_if<Offset>()) {
			locs.emplace(offset->from);
		} else if (auto between = equation.get_if<Between>()) {
			locs.emplace(between->a);
			locs.emplace(between->b);
		}
	}
	return locs | std::ranges::to<std::vector<locid>>();
}

static std::pair<pos_t<xy>, pos_t<xy>> solve(const locid goal_a, const locid goal_b, const Input &equations) {
	const auto locations = all_locations(equations);

	const arma::uword unique_locations = locations.size();
	const arma::uword unique_equations = equations.size();
	const arma::uword rows = equations.size() * 2 + 1;
	const arma::uword columns = unique_locations * 2 + 1;
#ifdef ARMA_USE_SUPERLU
	arma::sp_mat A(rows, columns);
#else
	arma::mat A(rows, columns);
#endif
	arma::vec B(rows);
	A(0, 0) = 1;
	for (arma::uword row = 0; row < rows; ++row) B(row) = 0;
	B(0) = 1;
	for (arma::uword equation_index = 0; equation_index < unique_equations; ++equation_index) {
		const auto &[lid, equation] = equations[equation_index];
		for (bool doing_y_row : std::array{false, true}) {
			// 2 * equation_index = x equation row, 2 * equation_index + 1 = y equation row
			arma::uword row = equation_index * 2 + 1 + doing_y_row;
			if (auto at = equation.get_if<At>()) {
				A(row, 0) = doing_y_row ? at->pos.y : at->pos.x;
			} else if (auto offset = equation.get_if<Offset>()) {
				A(row, 0) = doing_y_row ? offset->offset.y : offset->offset.x;
			}
			for (arma::uword location_index = 0; location_index < unique_locations; ++location_index) {
				auto lilid = locations[location_index];
				for (bool doing_y_column : std::array{false, true}) {
					// 2 * location_index = x location column, 2 * location_index + 1 = y location column
					// +1 for const column
					arma::uword col = location_index * 2 + 1 + doing_y_column;
					if (doing_y_column != doing_y_row)
						continue;
					if (auto at = equation.get_if<At>()) {
						if (lid == lilid) {
							A(row, col) = (-1);
						}
					} else if (const auto offset = equation.get_if<Offset>()) {
						if (lid == lilid) {
							A(row, col) = (-1);
						} else if (offset->from == lilid) {
							A(row, col) = (1);
						}
					} else if (const auto between = equation.get_if<Between>()) {
						if (lid == lilid) {
							A(row, col) = (-2);
						} else if (between->a == lilid || between->b == lilid) {
							A(row, col) = (1);
						}
					}
				}
			}
		}
	}

#ifdef ARMA_USE_SUPERLU
	arma::vec X = arma::spsolve(A, B);
#else
	arma::vec X = arma::solve(A, B);
#endif
	const double scale = X(0);
	std::pair<pos_t<xy>, pos_t<xy>> result{};
	for (int location_index = 0; location_index < unique_locations; ++location_index) {
		if (locations[location_index] == goal_a)
			result.first = {.x = static_cast<int>(X(location_index * 2 + 1) / scale), .y = static_cast<int>(X(location_index * 2 + 2) / scale)};
		else if (locations[location_index] == goal_b)
			result.second = {.x = static_cast<int>(X(location_index * 2 + 1) / scale), .y = static_cast<int>(X(location_index * 2 + 2) / scale)};
	}
	return result;
}

static Input input(std::string_view input) {
	Input result{};
	do {
		const std::string_view locstr = read_until(input, ' ');
		const locid lid = to_locid(locstr);
		assert_check(input, "is ");
		if (check(input, "at ")) {
			const xy x = parse_num_from(input);
			assert_check(input, ",");
			const xy y = parse_num_from(input);
			assert_check(input, "\n");
			result.emplace_back(lid, At{{.x = x, .y = y}});
		} else if (check(input, "between ")) {
			const std::string_view astr = read_until(input, ' ');
			const locid aid = to_locid(astr);
			assert_check(input, "and ");
			const std::string_view bstr = read_until(input, '\n');
			const locid bid = to_locid(bstr);
			result.emplace_back(lid, Between{.a = aid, .b = bid});
		} else {
			const xy x = parse_num_from_plus(input);
			assert_check(input, ",");
			const xy y = parse_num_from_plus(input);
			assert_check(input, " from ");
			const std::string_view fromstr = read_until(input, '\n');
			const locid fromid = to_locid(fromstr);
			result.emplace_back(lid, Offset{.from = fromid, .offset = {.x = x, .y = y}});
		}
	} while (!input.empty());
	return result;
}

static auto part_1(const Input &input) {
	auto solved = solve("SHOVEL"_locid, "X"_locid, input);
	return print_fun{[solved](std::ostream &os) { os << solved.first << ", " << solved.second; }};
}


#include "main.h"
