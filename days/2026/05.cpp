#include "shared.h"
#include "variant.h"
using n_t = int;

struct Append {
	n_t appended;
	[[nodiscard]] n_t apply(const n_t x) const { return x * 10 + appended; }
};

struct Multiply {
	n_t multiplied;
	[[nodiscard]] n_t apply(const n_t x) const { return x * multiplied; }
};

struct Divide {
	n_t divided;
	[[nodiscard]] n_t apply(const n_t x) const { return x / divided; }
};

struct Replace {
	char replaced_digit, replaced_with_digit;
	[[nodiscard]] n_t apply(n_t x) const {
		uint8_t digits[4]{};
		int length = 0;
		do {
			digits[length] = x % 10;
			x /= 10;
			++length;
		} while (x != 0);
		n_t result = 0;
		for (int i = length - 1; i >= 0; --i)
			if (digits[i] == replaced_digit)
				result = result * 10 + replaced_with_digit;
			else
				result = result * 10 + digits[i];
		return result;
	}
};

struct Octal {
	[[nodiscard]] n_t apply(n_t x) const {
		uint8_t digits[4]{};
		int length = 0;
		do {
			digits[length] = x & 7;
			x >>= 3;
			++length;
		} while (x != 0);
		n_t result = 0;
		for (int i = length - 1; i >= 0; --i) result = result * 10 + digits[i];
		return result;
	}
};

struct Backspace {
	[[nodiscard]] n_t apply(const n_t x) const { return x / 10; }
};

using Button = utils::variant<Append, Multiply, Divide, Replace, Octal, Backspace>;

using Input = std::vector<Button>;

static Input input(std::string_view in) {
	Input buttons{};
	do {
		assert_check(in, '[');
		if (check(in, "oct"))
			buttons.emplace_back(Octal{});
		else if (check(in, "bksp"))
			buttons.emplace_back(Backspace{});
		else if (check(in, "*")) {
			const int digit = in[0] - '0';
			in.remove_prefix(1);
			buttons.emplace_back(Multiply{digit});
		} else if (check(in, "/")) {
			const int digit = in[0] - '0';
			in.remove_prefix(1);
			buttons.emplace_back(Divide{digit});
		} else {
			const char digit = in[0] - '0';
			in.remove_prefix(1);
			if (check(in, "->")) {
				const char digit_2 = in[0] - '0';
				in.remove_prefix(1);
				buttons.emplace_back(Replace{.replaced_digit = digit, .replaced_with_digit = digit_2});
			} else {
				buttons.emplace_back(Append{digit});
			}
		}
		assert_check(in, ']');
	} while (check(in, " "));
	return buttons;
}

static n_t part_1(const Input &input) {
	static std::array<bool, 10000> seen{};
	seen.fill(false);
	n_t total = 0;
	for (const Button &button_1 : input) {
		n_t after_button_1 = button_1.visit([&](const auto &b) { return b.apply(0); });
		if (!seen[after_button_1]) {
			seen[after_button_1] = true;
			total += after_button_1;
		}
		for (const Button &button_2 : input) {
			n_t after_button_2 = button_2.visit([&](const auto &b) { return b.apply(after_button_1); });
			if (!seen[after_button_2]) {
				seen[after_button_2] = true;
				total += after_button_2;
			}
			for (const Button &button_3 : input) {
				n_t after_button_3 = button_3.visit([&](const auto &b) { return b.apply(after_button_2); });
				if (!seen[after_button_3]) {
					seen[after_button_3] = true;
					total += after_button_3;
				}
			}
		}
	}
	return total;
}

static n_t part_2(const Input &input) {
	static std::array<bool, 10000> seen{};
	seen.fill(false);
	std::vector<n_t> queue{};
	queue.push_back(0);
	n_t total = 0;
	while (!queue.empty()) {
		n_t current = queue.back();
		queue.pop_back();
		for (const Button &button : input) {
			n_t after_button = button.visit([&](const auto &b) { return b.apply(current); });
			if (after_button > 9999)
				continue;
			if (!seen[after_button]) {
				seen[after_button] = true;
				total += after_button;
				queue.push_back(after_button);
			}
		}
	}
	return total;
}

#include "main.h"
