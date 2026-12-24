#pragma once

#include "tvwidgets/tv.h"

#include <functional>
#include <string>

namespace tvw {

// TInputLine following the library theme; base of the specialised fields.
class LineEdit : public TInputLine {
public:
    explicit LineEdit(const TRect &bounds, int limit = 255);

    std::string text() const { return data; }
    virtual void setText(const std::string &text);

    TColorAttr mapColor(uchar index) override;

protected:
    void replaceText(const std::string &text);
    // Draws over the field, in the field colors.
    void overlay(int x, const std::string &text);
    void notifyOwner();
};

// Masked input (QLineEdit in Password mode). Ctrl+R shows the text when
// 'revealable'; a hidden password cannot be copied to the clipboard.
class PasswordLine : public LineEdit {
public:
    explicit PasswordLine(const TRect &bounds, int limit = 255);

    void setRevealed(bool revealed);
    bool revealed() const { return revealed_; }

    void draw() override;
    void handleEvent(TEvent &event) override;

    bool revealable = true;

private:
    bool revealed_ = false;
};

// Search field with a placeholder and a clear mark. Esc clears a non-empty
// field; onChange follows every edit.
class SearchLine : public LineEdit {
public:
    explicit SearchLine(const TRect &bounds, std::string placeholder = {},
                        int limit = 255);

    void setText(const std::string &text) override;
    void clear();

    void draw() override;
    void handleEvent(TEvent &event) override;

    std::function<void(const std::string &)> onChange;
    std::function<void(const std::string &)> onSubmit; // Enter

private:
    void changed();

    std::string placeholder_;
};

} // namespace tvw
