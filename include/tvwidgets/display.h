#pragma once

#include "tvwidgets/scrollarea.h"
#include "tvwidgets/tv.h"

#include <string>

namespace tvw {

// Progress indicator (QProgressBar), with an indeterminate mode animated by a
// timer.
class ProgressBar : public TView {
public:
    explicit ProgressBar(const TRect &bounds);

    void setRange(long maximum);
    void setValue(long value);
    long value() const { return value_; }
    int percent() const;
    void setIndeterminate(bool on);
    bool indeterminate() const { return indeterminate_; }
    void step(); // advances the animation

    void draw() override;
    void handleEvent(TEvent &event) override;
    TPalette &getPalette() const override;
    TColorAttr mapColor(uchar index) override;
    void shutDown() override;

private:
    long value_ = 0, max_ = 100;
    bool indeterminate_ = false;
    int phase_ = 0;
    TTimerId timer_ = nullptr;
};

// Titled frame around related widgets (QGroupBox). Widgets are placed in the
// group's own coordinates, inside the frame.
class GroupBox : public TabGroup {
public:
    GroupBox(const TRect &bounds, const std::string &title);

    void add(TView *view);
};

} // namespace tvw
