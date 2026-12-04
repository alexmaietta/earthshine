# Development Guidelines

## Project Conventions

- C++17. Headers use `.h`.
- Headers and sources live side by side in `src/earthshine/` and are included as `"earthshine/<file>.h"`.
- Unit tests are `tests/unit/utest_<category>_<name>.cpp`, each built as its own executable and listed in `EARTHSHINE_UNIT_TESTS` in `tests/CMakeLists.txt`.
- Names of physical quantities end in their unit, such as `phaseDeg`, `phaseRad`, `wavelengthUm`, `distanceKm` and `solidAngleSr`, so degrees and radians are never ambiguous. Geometry from the paper's tables is in degrees, trigonometry inside the model is in radians.
- Python bindings live in `python/` and build with nanobind into `earthshine._core`, one `python/src/<file>.cpp` per C++ header. They mirror the C++ API under Python names, snake_case for functions, methods and fields and UPPER_CASE for constants and enum members, and expose arrays as read-only NumPy views.
- Python tests are `tests/python/utest_<category>_<name>.py` and run under ctest when `EARTHSHINE_BUILD_PYTHON` is on.
- Naming follows `.clang-tidy`. Types, functions and methods are CamelCase, parameters, locals and struct fields are camelBack, private members take an `m_` prefix and constants a `k` prefix.

## Code Standards

These apply to C++ and CMake alike.

### Comments

- No code comments. If code needs one, rename or restructure it instead.
- Exceptions are SPDX license headers, closing namespace comments such as `} // namespace earthshine`, which clang-format maintains, and tool directives such as `NOLINT`.
- Paper references are also allowed, so the implementation traces back to its source. Keep them short and put them on the line that implements the referenced piece. Cite Glenar et al. 2019 by equation, section, table or figure, as in `// Eq. 5` or `// Sec. 6.1, Table 1`, and the published coefficient file as `// data file`. Say nothing else in them.
- No commented-out code.

### Whitespace and Layout

- Code should be understandable at a glance. Use blank lines to split a function body into groups of related statements, each reading as one step.
- Keep each group about one thing, such as gathering inputs, validating them, doing the work or building the result.
- Use a single blank line between groups, never several.
- Declare variables near their first use.
- Order files top-down, public high-level code first and its details below. Keep related functions together.

### Functions

- Small enough to read in one pass. One thing, at one level of abstraction, named for what it does.
- Extract a helper only when logic is reused or it names a distinct concept that clearly helps the caller.
- Never wrap a one-line call in a helper. Inline it at each use, even when it repeats.
- Few parameters. Group related values into a struct. No boolean flags that switch behavior, split the function or take an enum.
- Either change state or answer a question, never both. No hidden side effects.
- Return early on guard conditions.

### Naming

- Names reveal intent and are pronounceable and searchable. Only use well-established abbreviations.
- Functions are verbs, types are nouns.
- One word per concept. Don't mix `get`, `fetch` and `retrieve`.
- Name complex conditions with a local variable.
- No magic numbers, use named constants.

## Code Quality

### Clean Code

- **DRY** - every piece of knowledge has one home.
- **Small, cohesive classes** - one responsibility. Fields that split into unrelated groups mean two classes.
- **Law of Demeter** - talk to immediate collaborators only, no `a.b().c().d()` chains.
- **Errors** - don't let error handling bury the main logic. Use the project's error types and fail clearly where the problem is detected.
- **No null** - prefer references, `std::optional`, empty containers or an error.
- **Separate construction from use** - wire dependencies in one place and pass them in.
- **One type switch** - a `switch` over a kind lives in a single factory or dispatch point.
- **No dead code** - delete unused functions, parameters, branches and includes.
- **Boy Scout rule** - leave touched code a little cleaner, within scope.
- **Clean tests** - fast, independent, repeatable, self-validating and written with the code.

### Clean Design Over Hacks

- Fix the root cause in the design, not the symptom downstream.
- No ad hoc special cases for a particular input or test. Model genuinely special cases explicitly.
- Don't stack workarounds. If a fix needs another fix, restructure.
- If a change doesn't fit cleanly, refactor first.
- Never silence a problem by swallowing errors, loosening tolerances, disabling warnings or skipping tests.
- No temporary code.
- If a clean fix is out of scope or needs a design decision, say so and stop.

### SOLID

- **Single responsibility** - keep concerns like data loading, lookup and the model's arithmetic in separate types.
- **Open/closed** - a new variant means new code, not edits to every existing implementation.
- **Liskov substitution** - every implementation honors the same contract, including errors and determinism.
- **Interface segregation** - small, focused interfaces.
- **Dependency inversion** - depend on abstractions, not on concrete details.

Apply these to real problems. Introduce an interface only when there is a second implementation or a clear need for one.

## Testing

- Tests are fast. Use the smallest inputs that exercise the behavior, and keep the whole suite quick enough to run on every change.
- Maximize impact per second of runtime. Each test covers distinct behavior or code paths, with no near-duplicates.
- Test behavior through the public interface, not implementation details, so refactors don't break tests.
- Every bug fix comes with a regression test that fails before the fix and passes after. Keep it as small and fast as the rest of the suite.
- Tests are deterministic. Use fixed seeds, no sleeps or timing assumptions, and no dependence on test order.
- Assertions are specific. A failure should point at what broke without needing a debugger.
- Prefer many small unit tests over few large integration tests. Add a slower test only when a faster one can't catch the problem.
