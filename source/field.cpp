#include "tvwidgets/field.h"

#include "tvwidgets/commands.h"
#include "tvwidgets/theme.h"

#include "background.h"

#include <algorithm>
#include <utility>

namespace tvw {

class Field::Message : public TView {
public:
    Message(const TRect &bounds, const Field &field)
        : TView(bounds), field_(field)
    {
    }

    void draw() override
    {
        const bool failed = !field_.error_.empty();
        TColorAttr color = getColor(1)[0];
        if (!themeColor(failed ? Role::Error : Role::Hint, color) && failed)
            color.setForeground(TColorBIOS(0x4)); // red on the dialog
        TDrawBuffer b;
        b.moveChar(0, ' ', color, static_cast<ushort>(size.x));
        const std::string text =
            failed ? "! " + field_.error_ : field_.hint_;
        b.moveStr(0, text, color, static_cast<ushort>(size.x));
        writeLine(0, 0, static_cast<short>(size.x), 1, b);
    }

    TPalette &getPalette() const override
    {
        static TPalette palette("\x06", 1); // static text
        return palette;
    }

private:
    const Field &field_;
};

Field::Field(const TRect &bounds, TView *control)
    : TabGroup(bounds), control_(control)
{
    background_ = new Background(getExtent());
    insert(background_);
    message_ = new Message(TRect(0, 0, size.x, 1), *this);
    insert(message_);
    control_->growMode = 0;
    insert(control_);
    TRect area = getExtent();
    changeBounds(TRect(origin.x, origin.y, origin.x + area.b.x,
                       origin.y + area.b.y));
    selectFirst();
}

void Field::setHint(const std::string &hint)
{
    hint_ = hint;
    message_->drawView();
}

void Field::setValidator(std::function<std::string()> validator)
{
    validator_ = std::move(validator);
}

bool Field::validate()
{
    error_ = validator_ ? validator_() : std::string();
    checked_ = !error_.empty();
    message_->drawView();
    return error_.empty();
}

void Field::setError(const std::string &message)
{
    error_ = message;
    checked_ = false;
    message_->drawView();
}

void Field::handleEvent(TEvent &event)
{
    // Read before the event is consumed.
    const bool input =
        event.what == evKeyDown || event.what == evMouseDown ||
        event.what == evCommand ||
        (event.what == evBroadcast && event.message.command == cmValueChanged);
    TabGroup::handleEvent(event);
    if (input && checked_)
        validate();
}

void Field::setState(ushort aState, Boolean enable)
{
    TabGroup::setState(aState, enable);
    if ((aState & sfFocused) && enable)
        visited_ = true;
    // Deselected, not merely unfocused: a popup of the control takes the focus
    // only. Hiding deselects too, when other widgets may be gone already.
    else if ((aState & sfSelected) && !enable && visited_ &&
             (state & sfVisible))
        validate();
}

void Field::changeBounds(const TRect &bounds)
{
    setBounds(bounds);
    clip = getExtent();
    TRect all = getExtent();
    background_->setBounds(all);
    const int height = std::max(size.y - 1, 1);
    TRect top(0, 0, size.x, height);
    control_->changeBounds(top);
    TRect bottom(0, height, size.x, height + 1);
    message_->setBounds(bottom);
    drawView();
}

Boolean Field::valid(ushort command)
{
    if (!TabGroup::valid(command))
        return False;
    // Cancelling and moving the focus are always allowed.
    if (command == cmValid || command == cmCancel ||
        command == cmReleasedFocus || validate())
        return True;
    // Not focus(): it does nothing for a selected view, and the groups above
    // may have their focus elsewhere.
    for (TView *view = this; view->owner && !(view->state & sfModal);
         view = view->owner)
        view->select();
    return False;
}

} // namespace tvw
