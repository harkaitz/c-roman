# ROMAN

Convert between roman and arabic numerals.

The program accepts one or more values and, by default, **flips** each
one to the other notation:

- arabic input becomes roman output
- roman input becomes arabic output

It also supports explicit output mode selection, numeral type detection,
zero, negative values, and parenthesized thousands for large numbers.

    Usage: roman [OPTS] -- NUMBER...
    
    Options:

    - `-e` output roman numerals
    - `-d` output arabic numerals
    - `-t` print the detected input type: `roman` or `arabic`
    - `--` stop option parsing so values such as `-1` are treated as input

You may pass multiple arguments:

    $ roman X 42 N
    10
    XLII
    0

## Supported notation

The parser understands `I`, `V`, `X`, `L`, `C`, `D`, and `M`.
Input is case-insensitive.

The program supports the *vinculum-style* extension using parentheses,
where the parenthesized value is *multiplied by 1000*. Nested parentheses
are also supported.

Examples:

- `(V)` = 5000
- `(X)` = 10000
- `(IV)` = 4000
- `(X)IV` = 10004
- `((X))` = 10000000

*Zero* is represented as `N`.

    $ roman 0
    N
    $ roman N
    0

*Negative values* are supported by a leading minus sign.

    $ roman -- -1
    -I
    $ roman -d -- -IV
    -4

## Conversion behavior

Without `-e` or `-d`, the program detects the input type and converts
it to the opposite one.

    $ roman 4000
    (IV)
    $ roman 5000
    (V)
    $ roman 123456
    (CXXIII)CDLVI
    $ roman XLII
    42

Force roman output

    $ roman -e -- 9 4000 10004
    IX
    (IV)
    (X)IV

Force arabic output.

    $ roman -d IX '(X)IV' N
    9
    10004
    0

Print only the detected type.

    $ roman -t 42 IX '(V)'
    arabic
    roman
    roman

## Permissive parsing

Roman input is parsed permissively rather than validated against a
strict canonical grammar. That means many non-canonical forms are still
accepted and interpreted numerically.

For example, inputs such as these are accepted:

    $ roman -d IIII
    4
    $ roman -d VIIII
    9

So this tool is best understood as a practical converter, not a strict
roman numeral validator.

## Limits

Arabic input is stored as `unsigned long`, so the maximum accepted arabic
value is the maximum representable `unsigned long` on your platform.

On a typical 64-bit system that is:

    $ roman 18446744073709551615
    ((((((XVIII)CDXLVI)DCCXLIV)LXXIII)DCCIX)DLI)DCXV
    $ roman 18446744073709551616
    Error: invalid positive number

A very large round trip example:

    roman -- 56253871625368 | tee /dev/stderr | xargs roman --
    ((((LVI)CCLIII)DCCCLXXI)DCXXV)CCCLXVIII
    56253871625368

## Style guide

This project follows the OpenBSD kernel source file style guide (KNF).

Read the guide [here](https://man.openbsd.org/style).

## Collaborating

Feel free to open bug reports and feature/pull requests.

More software like this here:

1. [https://harkadev.com/prj/](https://harkadev.com/prj/)
2. [https://devreal.org](https://devreal.org)

