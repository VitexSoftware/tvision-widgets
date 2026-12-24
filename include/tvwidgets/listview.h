#pragma once

#include "tvwidgets/listmodel.h"
#include "tvwidgets/tv.h"

#include <functional>

namespace tvw {

// Single column list over a ListModel. The model and the scroll bar are not
// owned; int indices, horizontal scrolling with Left/Right.
class ListView : public TView {
public:
    ListView(const TRect &bounds, const ListModel *model,
             TScrollBar *vScrollBar = nullptr);

    void setModel(const ListModel *model);
    // Call after the model content changed.
    void reload();

    // -1 when there is no focusable row.
    int focused() const { return focused_; }
    void setFocused(int index);
    int topItem() const { return top_; }

    void draw() override;
    void handleEvent(TEvent &event) override;
    void setState(ushort aState, Boolean enable) override;
    void changeBounds(const TRect &bounds) override;
    TPalette &getPalette() const override;
    TColorAttr mapColor(uchar index) override;

    std::function<void(int)> onActivate;
    std::function<void(int)> onFocus;
    bool activateOnClick = false;
    bool alwaysShowFocus = false;

private:
    int count() const { return model_ ? model_->count() : 0; }
    bool selectable(int i) const;
    int nearest(int from, int direction) const;
    void move(int delta);
    void scrollIntoView();
    void updateScrollBar();
    void activate();

    const ListModel *model_;
    TScrollBar *bar_;
    int focused_ = -1;
    int top_ = 0;
    int left_ = 0;
};

} // namespace tvw
