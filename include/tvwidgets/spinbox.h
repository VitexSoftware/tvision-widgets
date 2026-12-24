#pragma once

#include "tvwidgets/lineedit.h"

namespace tvw {

// Number field (QDoubleSpinBox). Up/Down or the wheel step, PgUp/PgDn step
// ten times more. Typed text is applied on Enter or when focus leaves; both
// '.' and ',' are accepted as the decimal separator.
class DoubleSpinBox : public LineEdit {
public:
    explicit DoubleSpinBox(const TRect &bounds, int decimals = 2);

    double value() const;
    void setValue(double value);
    void setRange(double minimum, double maximum);
    void setStep(double step) { step_ = step; }
    void setSuffix(const std::string &suffix);
    void stepBy(int steps);

    void draw() override;
    void handleEvent(TEvent &event) override;
    void setState(ushort aState, Boolean enable) override;

    std::function<void(double)> onChange; // changes made by the user

private:
    double parse() const;
    void show(double value);
    void commit();

    int decimals_;
    double value_ = 0, min_ = 0, max_ = 99, step_ = 1;
    std::string suffix_;
};

class SpinBox : public DoubleSpinBox {
public:
    explicit SpinBox(const TRect &bounds) : DoubleSpinBox(bounds, 0) {}
    int value() const { return static_cast<int>(DoubleSpinBox::value()); }
};

} // namespace tvw
