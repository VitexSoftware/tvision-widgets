#pragma once

#include "tvwidgets/tv.h"

#include <functional>
#include <string>

namespace tvw {

// TButton with theme colors that also works one row high (QPushButton).
class Button : public TButton {
public:
    Button(const TRect &bounds, const std::string &title, ushort command,
           ushort flags = bfNormal);

    void draw() override;
    void handleEvent(TEvent &event) override;
    TColorAttr mapColor(uchar index) override;
};

// Returns a new chain of menu items; the menu takes ownership of them.
using MenuFactory = std::function<TMenuItem &()>;

// Button opening a menu of actions (QToolButton with a menu). The chosen
// command goes to the owner as evCommand.
class DropDownButton : public TView {
public:
    DropDownButton(const TRect &bounds, std::string title, MenuFactory menu);

    void open();

    void draw() override;
    void handleEvent(TEvent &event) override;
    void setState(ushort aState, Boolean enable) override;
    TPalette &getPalette() const override;
    TColorAttr mapColor(uchar index) override;

private:
    std::string title_;
    MenuFactory menu_;
};

// Call from handleEvent: opens the menu on a right click or Shift+F10 over
// 'view' and consumes the event. The command goes to the view's owner.
bool contextMenu(TView &view, TEvent &event, const MenuFactory &menu);

} // namespace tvw
