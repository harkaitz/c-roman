#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <getopt.h>

#define NL "\n"

char const HELP[] =
    "Usage: roman [OPTS] NUMBER..."                  NL
    ""                                               NL
    "Convert between roman and arabic numerals."     NL
    ""                                               NL
    "  -e  : Output roman numerals."                 NL
    "  -d  : Output arabic numerals."                NL
    "  -t  : Print the detected input type: `roman` or `arabic`"               NL
    "  --  : Stop option parsing so values such as `-1` are treated as input." NL
    ""                                                                         NL
    "Copyright (c) 2026 Harkaitz Agirre Ezama, all rights reserved."           NL
    ;

typedef struct {
	unsigned int value;
	const char *roman;
} RomanMap;

static const RomanMap roman_map[] = {
	{1000, "M"}, {900, "CM"}, {500, "D"}, {400, "CD"},
	{100, "C"},  {90, "XC"},  {50, "L"},  {40, "XL"},
	{10, "X"},   {9, "IX"},   {5, "V"},   {4, "IV"},
	{1, "I"}
};

static int is_arabic(const char *s);
static int parse_arabic(const char *s, unsigned long *out);
static int roman_to_arabic(const char *s, unsigned long *out);
static int arabic_to_roman(unsigned long n, char *out, size_t size);

int
main(int _argc, char **_argv)
{
	char          roman[4096];
	int           opt;
	bool          output_flip = true;
	bool          output_arabic = false;
	bool          print_type = false;

	if (_argc == 1 || !strcmp(_argv[1], "-h") || !strcmp(_argv[1], "--help")) {
		fputs(HELP, stdout);
		return 0;
	}

	while((opt = getopt(_argc, _argv, "ret")) != -1) {
		switch (opt) {
		case 'e': output_flip = false; output_arabic = false; break;
		case 'd': output_flip = false; output_arabic = true;  break;
		case 't': print_type = true; break;
		case '?':
		default:
			return 1;
		}
	}

	for (int i=optind; i<_argc; i++) {
		char *arg = _argv[i];
		char *neg = "";
		if (_argv[i][0]=='-') {
			arg++;
			neg = "-";
		}
		
		bool input_arabic = is_arabic(arg);
		if (print_type) {
			printf("%s\n", (input_arabic)?"arabic":"roman");
			continue;
		}
		if (output_flip) {
			output_arabic = !input_arabic;
		}
		unsigned long value;
		if (input_arabic) {
			if (parse_arabic(arg, &value) != 0) {
				fprintf(stderr, "Error: invalid positive number\n");
				return 1;
			}
		} else {
			if (roman_to_arabic(arg, &value) != 0 || value < 0) {
				fprintf(stderr, "Error: invalid Roman numeral\n");
				return 1;
			}
		}
		if (output_arabic) {
			printf("%s%lu\n", neg, value);
		} else {
			if (arabic_to_roman(value, roman, sizeof(roman)) != 0) {
				fprintf(stderr, "Error: could not convert number\n");
				return 1;
			}
			printf("%s%s\n", neg, roman);
		}
	}

	return 0;
}

static int
roman_char_value(char c)
{
	switch (toupper((unsigned char)c)) {
	case 'I': return    1;
	case 'V': return    5;
	case 'X': return   10;
	case 'L': return   50;
	case 'C': return  100;
	case 'D': return  500;
	case 'M': return 1000;
	default: return 0;
	}
}

static int
append_char(char *out, size_t size, size_t *used, char ch)
{
	if (*used + 1 >= size) {
		return -1;
	}
	out[*used] = ch;
	(*used)++;
	out[*used] = '\0';
	return 0;
}

static int
append_str(char *out, size_t size, size_t *used, const char *text)
{
	size_t len = strlen(text);
	if (*used + len >= size) {
		return -1;
	}
	memcpy(out + *used, text, len);
	*used += len;
	out[*used] = '\0';
	return 0;
}

static int
append_roman_basic(unsigned long n, char *out, size_t size, size_t *used)
{
	size_t i;
	for (i = 0; i < sizeof(roman_map) / sizeof(roman_map[0]); i++) {
		while (n >= roman_map[i].value) {
			if (append_str(out, size, used, roman_map[i].roman) != 0) {
				return -1;
			}
			n -= roman_map[i].value;
		}
	}
	return 0;
}

static int
arabic_to_roman_rec(unsigned long n, char *out, size_t size, size_t *used)
{
	unsigned long high;
	unsigned long low;

	if (n == 0) {
		out[0] = 'N';
		out[1] = '\0';
		return 0;
	}

	if (n < 1) {
		return -1;
	}

	if (n < 4000) {
		return append_roman_basic(n, out, size, used);
	}

	high = n / 1000;
	low = n % 1000;

	if (append_char(out, size, used, '(') != 0) {
		return -1;
	}
	if (arabic_to_roman_rec(high, out, size, used) != 0) {
		return -1;
	}
	if (append_char(out, size, used, ')') != 0) {
		return -1;
	}
	if (low > 0 && append_roman_basic(low, out, size, used) != 0) {
		return -1;
	}

	return 0;
}

static int
arabic_to_roman(unsigned long n, char *out, size_t size)
{
	size_t used = 0;
	out[0] = '\0';
	return arabic_to_roman_rec(n, out, size, &used);
}

static int
parse_roman_segment(const char *s, size_t start, size_t end, unsigned long *out)
{
	unsigned long total = 0;
	int prev = 0;
	size_t i;

	for (i = end; i > start; i--) {
		int v = roman_char_value(s[i - 1]);
		if (v == 0) {
			return -1;
		}
		if (v < prev) {
			if (total < (unsigned long)v) {
				return -1;
			}
			total -= (unsigned long)v;
		} else {
			if (total > ULONG_MAX - (unsigned long)v) {
				return -1;
			}
			total += (unsigned long)v;
			prev = v;
		}
	}

	*out = total;
	return 0;
}

static int
add_checked(unsigned long *total, unsigned long value)
{
	if (*total > ULONG_MAX - value) {
		return -1;
	}
	*total += value;
	return 0;
}

static int
parse_expr(const char *s, size_t *pos, unsigned long *out)
{
	unsigned long total = 0;

	while (s[*pos] != '\0' && s[*pos] != ')') {
		if (s[*pos] == '(') {
			unsigned long inner;

			(*pos)++;
			if (parse_expr(s, pos, &inner) != 0) {
				return -1;
			}
			if (s[*pos] != ')') {
				return -1;
			}
			(*pos)++;
			if (inner > ULONG_MAX / 1000) {
				return -1;
			}
			if (add_checked(&total, inner * 1000) != 0) {
				return -1;
			}
		} else {
			unsigned long part;
			size_t start = *pos;

			while (roman_char_value(s[*pos]) > 0) {
				(*pos)++;
			}
			if (start == *pos) {
				return -1;
			}
			if (parse_roman_segment(s, start, *pos, &part) != 0) {
				return -1;
			}
			if (add_checked(&total, part) != 0) {
				return -1;
			}
		}
	}

	*out = total;
	return 0;
}

static int
roman_to_arabic(const char *s, unsigned long *out)
{
	size_t pos = 0;
	if (s[0] == '\0') {
		return -1;
	}
	if (s[0] == 'N' && s[1] == '\0') {
		*out = 0;
		return 0;
	}
	if (parse_expr(s, &pos, out) != 0) {
		return -1;
	}
	if (s[pos] != '\0') {
		return -1;
	}
	return 0;
}

static int
is_arabic(const char *s)
{
	size_t i;
	if (*s == '\0') {
		return 0;
	}
	for (i = 0; s[i]; i++) {
		if (!isdigit((unsigned char)s[i])) {
			return 0;
		}
	}
	return 1;
}

static int
parse_arabic(const char *s, unsigned long *out)
{
	char *end;
	unsigned long value;

	errno = 0;
	value = strtoul(s, &end, 10);
	if (errno != 0 || *end != '\0' || value < 0) {
		return -1;
	}

	*out = value;
	return 0;
}


