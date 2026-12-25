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
| `PillBox` | multi selection shown as tags (selectize) |
| `Button`, `ProgressBar`, `GroupBox` | QPushButton, QProgressBar, QGroupBox |
| `ScrollArea` | QScrollArea |
| `HBox`, `VBox`, `GridLayout`, `FormLayout` | Qt layouts |

## Screenshots

Taken from the gallery (`examples/gallery`, Czech labels) with the default
Turbo Vision palette.

| | |
|---|---|
| ![Form dialog](docs/screenshots/form.png) | ![More widgets](docs/screenshots/more.png) |

### ComboBox

![ComboBox with its list open](docs/screenshots/combobox.png)

### EditableComboBox

Filters while typing; the items here come from a provider function.

![EditableComboBox filtering records](docs/screenshots/editablecombobox.png)

### SpinBox, DoubleSpinBox

![SpinBox and DoubleSpinBox](docs/screenshots/spinbox.png)

### DateEdit with Calendar

`TimeEdit` is visible in the second dialog above.

![DateEdit with the calendar popup](docs/screenshots/dateedit.png)

### PasswordLine, SearchLine

![PasswordLine and SearchLine](docs/screenshots/lineedit.png)

### DropDownButton, Button

![DropDownButton with its menu, next to two buttons](docs/screenshots/dropdownbutton.png)

### Context menu

![Context menu of a line edit](docs/screenshots/contextmenu.png)

### GroupBox, CheckBox, CheckList

![GroupBox with a CheckBox and a CheckList](docs/screenshots/checks.png)

### PillBox

Several chosen items as tags. Typing (or Enter, Space, Alt+Down) opens a
filtered list of the remaining ones; a click on `×`, Delete or Backspace
removes a tag. Rows that do not fit are scrolled.

![PillBox with a scroll bar](docs/screenshots/pillbox.png)

```cpp
auto *topics = new tvw::PillBox(TRect(2, 2, 60, 6));
topics->setItems({{"Bank", "1"}, {"Invoicing", "2"}});
topics->setSelectedData({"2"}); // selectedData() reads them back
```

### ProgressBar

Determinate and indeterminate.

![Two progress bars](docs/screenshots/progressbar.png)

`ScrollArea` is the scrolling part of the first dialog; `FormLayout` and `HBox`
arrange the fields and buttons of the second one.

To regenerate the images after a change, build and run
`python3 docs/screenshots.py build` (needs `tmux`, `python3-pil`,
`fonts-dejavu` and the `cs_CZ.UTF-8` locale).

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
