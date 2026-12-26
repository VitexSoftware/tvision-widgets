#pragma once

#include "tvwidgets/scrollarea.h"
#include "tvwidgets/tv.h"

#include <functional>
#include <string>

namespace tvw {

// A control with a line under it for a hint or an error message. It goes where
// the control would, e.g. into FormLayout::addRow().
//
// The validator returns the error message, or an empty string if the value is
// fine. It runs when the user leaves the field and when the dialog is being
// accepted (which an error prevents); an error it reported disappears as soon
// as the value is corrected.
class Field : public TabGroup {
public:
    // The control is owned; it gets the whole height but the last line.
    Field(const TRect &bounds, TView *control);

    TView *control() const { return control_; }

    void setHint(const std::string &hint);
    void setValidator(std::function<std::string()> validator);

    // Runs the validator and shows the result; true if there is no error.
    bool validate();
    // An error found elsewhere, e.g. by a server. It stays until the next
    // validate(), so until the user leaves the field.
    void setError(const std::string &message);
    void clearError() { setError({}); }
    const std::string &error() const { return error_; }

    void handleEvent(TEvent &event) override;
    void setState(ushort aState, Boolean enable) override;
    void changeBounds(const TRect &bounds) override;
    Boolean valid(ushort command) override;

private:
    class Message;

    TView *control_;
    TView *background_;
    Message *message_;
    std::function<std::string()> validator_;
    std::string hint_, error_;
    bool visited_ = false; // the user has been in the field
    bool checked_ = false; // error_ comes from the validator
};

} // namespace tvw
