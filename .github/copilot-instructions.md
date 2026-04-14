# Copilot Instructions

## C Style Preferences

- **Modern Standards**: Use modern language features from both the ISO standard and available compiler extensions.
- **Pointer Conversions**: Avoid explicit pointer casting unless absolutely required, as C handles implicit conversions (e.g., from `void *`).
- **Standard Operators**: Prefer the expression form of `sizeof` (e.g., `sizeof *ptr`) over the type form (e.g., `sizeof(type)`).
- **Operator Precedence**: Avoid unnecessary parentheses in arithmetic and logical expressions; rely on standard order of operations for clarity.
- **Type Definitions**: Avoid `typedef` for non-function types. Use `struct`, `union`, and `enum` tags directly.
