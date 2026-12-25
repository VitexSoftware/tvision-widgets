# tvision-widgets

Qt-like widgets for [Turbo Vision](https://github.com/magiblot/tvision):
C++17, static library `tvwidgets`, namespace `tvw`. Used by terminal
applications such as `multiflexi-tui` and `abraflexi-tui`.

Progress and known gaps are kept in `NOTES.md`; the user documentation is
`README.md`.

## Layout

| Path | Content |
|---|---|
| `include/tvwidgets/` | public headers, all included by `tvwidgets.h` |
| `source/` | implementation and internal headers (`background.h`, `filterpopup.h`, `i18n.h`) |
| `tests/` | GoogleTest; `harness.h` provides an off-screen `Screen` |
| `examples/gallery/` | `tvwidgets-gallery`: F2, F3, F4 dialogs, `--dark` |
| `po/cs.po` | Czech translation of the library texts |
| `docs/` | screenshots and `screenshots.py`, which generates them |
| `debian/` | packaging, man page, both Jenkinsfiles |

## Build and test

Needs `libtvision-dev`, `gettext` and `libgtest-dev`.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
./build/tvwidgets-gallery
dpkg-buildpackage -us -uc -b    # writes the packages to the parent directory
```

The library must build without warnings (`-Wall -Wextra`). For memory errors
use a second build directory `build-asan` with
`-fsanitize=address,undefined`.

## Conventions

- Texts in the API are UTF-8 `std::string`. Measure them with `strwidth()`,
  not by length.
- Every widget works with both keyboard and mouse.
- `onChange` and `cmValueChanged` report changes made by the user only.
- Colors come from the dialog palette; the dark theme overrides them through
  `tvw::Role` in `theme.h`. Add new roles at the end of the enum.
- New translatable texts go to `po/cs.po`.

## Adding a widget

1. `include/tvwidgets/<name>.h` and `source/<name>.cpp`; add the source to
   `CMakeLists.txt` and the header to `tvwidgets.h`.
2. Tests in `tests/`, listed in `tests/CMakeLists.txt`.
3. Show it in the gallery (and in `debian/tvwidgets-gallery.1` if the dialogs
   or keys change).
4. `README.md`: a row in the widget table and a section with a screenshot.
   Add it to `docs/screenshots.py` and run
   `python3 docs/screenshots.py build` (needs `tmux` and `python3-pil`). It
   rewrites all images; revert those that differ only by the current date.
5. `NOTES.md` and `debian/changelog`.

## Versioning

The version is in `CMakeLists.txt` and `debian/changelog`; keep them equal.
The CMake package is `SameMinorVersion` compatible: raising the minor version
breaks `find_package()` in the applications until they are updated.

## Release

A push to `main` starts the testing build in Jenkins (`debian/Jenkinsfile`);
`debian/Jenkinsfile.release` builds for the production repository. Keep
`debian:forky` in the distribution list of both.

Redmine: project tasks are subtasks of vitex#387.
