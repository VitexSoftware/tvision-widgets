#pragma once

#include "tvwidgets/lineedit.h"

#include <functional>
#include <string>

namespace tvw {

// Calendar date; the default constructed value means "no date".
struct Date {
    int year = 0, month = 0, day = 0;

    bool valid() const;
    int weekday() const; // 0 = Monday
    Date addDays(int days) const;
    Date addMonths(int months) const; // the day is clipped to the month
    std::string toIso() const;        // YYYY-MM-DD, empty if invalid
    std::string toDisplay() const;    // DD.MM.YYYY, empty if invalid

    static int daysInMonth(int year, int month);
    static Date today();
    // Accepts D.M.YYYY, D.M. (this year), DDMMYYYY and YYYY-MM-DD.
    static Date parse(const std::string &text);

    bool operator==(const Date &o) const
    {
        return year == o.year && month == o.month && day == o.day;
    }
    bool operator!=(const Date &o) const { return !(*this == o); }
};

// Month view, 22x8, week starting on Monday (QCalendarWidget). Arrows move by
// day and week, PgUp/PgDn by month, Ctrl+PgUp/PgDn by year, T is today.
class Calendar : public TView {
public:
    explicit Calendar(const TRect &bounds);

    Date date() const { return date_; }
    void setDate(const Date &date); // an invalid date shows today

    void draw() override;
    void handleEvent(TEvent &event) override;
    void setState(ushort aState, Boolean enable) override;
    TPalette &getPalette() const override;
    TColorAttr mapColor(uchar index) override;

    std::function<void(const Date &)> onPick; // Enter or click on a day

private:
    Date date_;
};

// Date field with a calendar popup (QDateEdit). Alt+Down or a click on the
// arrow opens it, Up/Down step by a day.
class DateEdit : public LineEdit {
public:
    explicit DateEdit(const TRect &bounds);

    Date date() const;
    void setDate(const Date &date);
    void open();

    void draw() override;
    void handleEvent(TEvent &event) override;
    void setState(ushort aState, Boolean enable) override;

    bool allowEmpty = true;
    std::function<void(const Date &)> onChange; // changes made by the user

private:
    void apply(const Date &date);
    void commit();

    Date date_;
};

// HH:MM field (QTimeEdit). Up/Down change the hours or the minutes, depending
// on where the cursor is.
class TimeEdit : public LineEdit {
public:
    explicit TimeEdit(const TRect &bounds);

    // Minutes since midnight, -1 when empty.
    int minutes() const;
    void setMinutes(int minutes);
    // Accepts H:M, HHMM and a bare hour; -1 if unreadable.
    static int parse(const std::string &text);

    void handleEvent(TEvent &event) override;
    void setState(ushort aState, Boolean enable) override;

    std::function<void(int)> onChange;

private:
    void apply(int minutes);
    void commit();

    int minutes_ = -1;
};

} // namespace tvw
