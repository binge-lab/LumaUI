# Development process and project statistics

[English README](../readme_en.md) · [中文](PROJECT_STATS.md) · [Statistics data](project-stats.json)

Measured as of **2026-12-05 (Asia/Shanghai)**, source version **v1.20.29**.

## The author's account

**LumaUI is a project I generated and iteratively developed through natural-language conversations using a ChatGPT Pro subscription. ChatGPT generates the code; I describe my ideas, verify the results, and guide improvements.**

I describe the controls, layouts, themes, and interactions I want and ask ChatGPT to generate the code. I then build and run the project, check the results, and report problems and new requirements for further changes. Repeating this process, from overall functionality to colors, focus indicators, hover behavior, captions, and dragging, has gradually shaped the project into what I wanted it to be.

This description of the development process is the author's account. The measurements below come from the repository's current changelog and source snapshot.

## Results

| Metric | Value | Evidence and scope |
|---|---:|---|
| Earliest traceable release date | 2026-09-09 | The v0.0.1 Release date in `releases.txt` |
| Latest source release date | 2026-12-05 | The v1.20.29 heading in `releases.txt` |
| Time from first release record to measurement date | 87 days | 2026-12-05 minus 2026-09-09 |
| Calendar dates, inclusive | **88 days** | Elapsed days plus one; used in the README |
| Release/revision entries | **114** | Recognized release headings, including separate revisions under the same version |
| Distinct version numbers | **111** | Deduplicated version numbers, including the initial release |
| Current main C/C++ files | **272** | LumaKit, LumaUI, LumaDesigner, and Examples, excluding the map-data source file |
| Current main C/C++ physical lines | **84,560** | Includes comments and blank lines |
| Current main C/C++ nonblank lines | **78,502** | Excludes whitespace-only lines; still includes comments |
| Current main C/C++ size | 3,025,410 bytes | Actual size of those 272 files |
| Distinct XAML layouts | 3 files, 2,764 lines | Identical file contents counted once; reported separately |
| Total characters/words in requirement prompts | **Not yet measured** | The full original conversation history is unavailable |
| Complete conversation rounds/generation count | **Not yet measured** | Changelog entries cannot replace conversation records |
| All code generated across past revisions | **Not yet measured** | The current snapshot does not include overwritten or deleted code |

## Measuring the period and iterations

Dates come from [the changelog](../releases.txt). The initial v0.0.1 release is dated 2026-09-09, the earliest starting point currently verifiable from the project files. Through 2026-12-05, this gives 87 elapsed days or 88 calendar dates inclusive. It measures the calendar span of the available project records, not working days or hours spent.

Release entries are identified with this pattern at the start of a line, covering `v...`, `LumaUI v...`, and `LumaSln v...` headings:

```regex
^(?:(?:LumaUI|LumaSln)\s+)?v(\d+\.\d+\.\d+)\b
```

There are 114 matching heading records. Version `v1.20.4` appears in two entries, and `v1.12.0` appears in three, giving 111 distinct version numbers. The initial release is included. Missing version numbers are not inferred. A single release can involve multiple conversations and code changes, so the README labels the verifiable iteration measure as release/revision entries.

The full headings, line locations, and changelog SHA-256 are recorded in [the statistics data](project-stats.json).

## Measuring source size

The main count covers C/C++ headers and implementation files under `LumaKit/`, `LumaUI/`, `LumaDesigner/`, and `Examples/`. The files currently use `.h` and `.cpp`; the tool also recognizes `.c`, `.cc`, `.cxx`, `.hh`, `.hpp`, `.hxx`, and `.inl`.

| Module | Files | Physical lines | Nonblank lines |
|---|---:|---:|---:|
| LumaKit | 19 | 1,507 | 1,287 |
| LumaUI | 187 | 70,198 | 65,078 |
| LumaDesigner | 29 | 7,214 | 6,849 |
| Examples | 37 | 5,641 | 5,288 |
| **Total** | **272** | **84,560** | **78,502** |

Text is decoded as UTF-8. Physical lines are counted with `splitlines()`; a line is nonblank when `line.strip()` is nonempty. Both measures include comments, so nonblank lines must not be described as comment-free code. There are no byte-identical files within the main C/C++ set.

The following are treated separately:

- **Map-data source file**: the opening comments in [MapDemoData.cpp](../Examples/LumaDemo/MapDemoData.cpp) attribute the world geometry to external Natural Earth data. The entire file is conservatively excluded to keep imported data out of the implementation count: one file and 2,292 lines. Including it would give 273 main C/C++ files and 86,852 lines.
- **XAML**: there are three distinct layouts with 2,764 lines. The resource-packaging copy of `MainWindow.xaml` is byte-identical to the Demo's main layout and is counted once.
- **Other files**: tests, tooling scripts, project configuration, resources, images, archives, logs, and documentation are excluded from the README's C/C++ figure.

The 84,560-line figure measures main source currently retained. It does not add up code generated and then rewritten, deleted, or replaced across past revisions, nor does it independently establish authorship of each line.

## Why the prompt total is pending

The available evidence consists of source files, the changelog, and partial conversation context. A complete original message collection covering the development history is unavailable. Release notes are commonly summarized by ChatGPT and do not represent the author's actual prompt text.

The README therefore marks prompt characters/words and complete conversation rounds as not yet measured. Their JSON values remain `null`, rather than zero or an estimate.

When a complete export of the LumaUI conversations is available, first establish the project scope, message roles, date range, and conversation branches, then count the user's original inputs. Chinese character counts, English word counts, and model tokens require separate definitions. The treatment of pasted error logs, code, and attachment references must also be documented.

## Reproduce the measurement

From the repository root:

```powershell
python .\Tools\MeasureProjectStats.py --as-of 2026-12-05 --output docs/project-stats.json
```

The tool uses only the Python standard library. It reads the changelog and current files and outputs the method, release entries, per-file line counts, and SHA-256 hashes. Omit `--output` to write to standard output. After source or date changes, regenerate the JSON and update the figures in both READMEs.

The tool does not recover missing conversations or convert source lines and release entries into prompt counts. Windows build, GUI, and screenshot verification status remains documented in the README and the corresponding release records.
