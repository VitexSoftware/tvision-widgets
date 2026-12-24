# tvision-widgets

Qt-like widgets for [Turbo Vision](https://github.com/magiblot/tvision)
terminal applications: C++17, UTF-8 `std::string` texts, keyboard and mouse.

| Widget | Qt counterpart |
|---|---|
| `ComboBox`, `EditableComboBox` | QComboBox, QCompleter |
| `DropDownButton`, `contextMenu()` | QToolButton with a menu, QMenu |
| `SpinBox`, `DoubleSpinBox` | QSpinBox, QDoubleSpinBox |
| `DateEdit`, `TimeEdit`, `Calendar` | QDateEdit, QTimeEdit, QCalendarWidget |
| `PasswordLine`, `SearchLine` | QLineEdit |
| `CheckBox`, `CheckList` | QCheckBox, checkable QListWidget |
| `Button`, `ProgressBar`, `GroupBox` | QPushButton, QProgressBar, QGroupBox |
| `ScrollArea` | QScrollArea |
| `HBox`, `VBox`, `GridLayout`, `FormLayout` | Qt layouts |

## Use

```cmake
find_package(tvision-widgets 0.1 CONFIG REQUIRED)
target_link_libraries(app PRIVATE tvwidgets::tvwidgets)
```

or `pkg-config --cflags --libs tvision-widgets`.

```cpp
#include <tvwidgets/tvwidgets.h>

auto *form = new tvw::FormLayout(TRect(2, 2, 40, 6));
auto *country = new tvw::ComboBox(TRect(0, 0, 20, 1));
country->setItems({{"Czechia", "CZ"}, {"Slovakia", "SK"}});
form->addRow("~C~ountry", country);
dialog->insert(form);
```

Widgets live inside an ordinary `TDialog`. Value changes are reported through
`onChange` and by a `cmValueChanged` broadcast to the owner.

Applications must call `setlocale(LC_ALL, "")` to get translated texts, and
their packages depend on `tvision-widgets-l10n` because the library is static.

## Build

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
./build/tvwidgets-gallery
```

Needs `libtvision-dev`, `gettext` and, for the tests, `libgtest-dev`.

## License

MIT
