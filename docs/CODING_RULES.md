# LumaSln Coding Rules - v1.5.0

1. Visual Studio 2022 and MSVC v143 are the development baseline.
2. Windows 10 is the minimum supported operating system.
3. Project-owned C++ code must not use C++ templates.
4. Project-owned C++ code must not use `std::`.
5. Project-owned C++ code must not use STL containers or STL strings.
6. WTL, ATL and MFC are not used.
7. Reusable primitive types belong in LumaKit rather than being reimplemented inside LumaUI.
8. LumaKit must never include or link against LumaUI.
9. LumaUI may depend on LumaKit.
10. UI coordinates are DIPs; Win32 pixel coordinates are converted at the native-window boundary.
11. Attached UI objects are UI-thread-affine. Cross-thread UI updates use `Dispatcher::Post` or `Dispatcher::Invoke`.
12. Shared non-UI state uses LumaKit synchronization primitives when multiple threads access the same object.
13. LumaKit containers are lightweight primitives and are not implicitly synchronized.
14. Comments, diagnostic strings, developer prompts and documentation are English.
15. Each Visual Studio project uses its own intermediate and output directories to prevent stale or cross-project object collisions.
16. New releases append itemized changes to `releases.txt`.
17. Release archives use `LumaSln_vNNN_YYYY_MM_DD.zip`.


## Source readability revision (2026-10-15)

- Use the root `.clang-format` configuration for project C++.
- Indent with four spaces; use Allman braces for existing blocks.
- Do not compress for/while loops, conditionals, switch cases or executable
  function bodies into one line. Put separate statements on separate lines.
- Put a blank line between definitions. Expand long argument lists and conditions
  at the configured 120-column limit where syntax permits it.
- Keep string literals, raw strings, SVG path data, include ordering, macro
  semantics and existing scope braces intact during formatting-only changes.
- The formatter does not add/remove braces or rewrite declarations. Braces can be
  added in a deliberate functional edit with its own review and regression tests.
- Format with `python Tools/FormatSources.py`; check without writing using
  `python Tools/FormatSources.py --check`. Pass `--clang-format` when the executable
  is not on PATH. The tool is not required to build the solution.
