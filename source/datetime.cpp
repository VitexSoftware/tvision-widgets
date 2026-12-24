#include "tvwidgets/datetime.h"

#include "i18n.h"
#include "tvwidgets/commands.h"
#include "tvwidgets/popup.h"
#include "tvwidgets/theme.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <ctime>

namespace tvw {

int Date::daysInMonth(int year, int month)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12)
        return 0;
    const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    return days[month - 1] + (month == 2 && leap ? 1 : 0);
}

bool Date::valid() const
{
    return year >= 1 && year <= 9999 && day >= 1 &&
           day <= daysInMonth(year, month);
}

namespace {
// Days since 1970-01-01 in the proleptic Gregorian calendar (H. Hinnant).
long toSerial(const Date &d)
{
    const long y = d.year - (d.month <= 2);
    const long era = (y >= 0 ? y : y - 399) / 400;
    const long yoe = y - era * 400;
    const long mp = (d.month + 9) % 12;
    const long doy = (153 * mp + 2) / 5 + d.day - 1;
    const long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

Date fromSerial(long z)
{
    z += 719468;
    const long era = (z >= 0 ? z : z - 146096) / 146097;
    const long doe = z - era * 146097;
    const long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const long mp = (5 * doy + 2) / 153;
    Date d;
    d.day = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    d.month = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    d.year = static_cast<int>(yoe + era * 400 + (d.month <= 2));
    return d;
}

std::string format(const char *pattern, int a, int b, int c)
{
    char buffer[48];
    std::snprintf(buffer, sizeof buffer, pattern, a, b, c);
    return buffer;
}
} // namespace

int Date::weekday() const
{
    const long s = toSerial(*this); // 1970-01-01 was a Thursday
    return static_cast<int>(((s + 3) % 7 + 7) % 7);
}

Date Date::addDays(int days) const
{
    const Date d = fromSerial(toSerial(*this) + days);
    return d.valid() ? d : *this;
}

Date Date::addMonths(int months) const
{
    const int total = year * 12 + month - 1 + months;
    Date d{total / 12, total % 12 + 1, 1};
    d.day = std::min(day, daysInMonth(d.year, d.month));
    return d.valid() ? d : *this;
}

std::string Date::toIso() const
{
    return valid() ? format("%04d-%02d-%02d", year, month, day) : "";
}

std::string Date::toDisplay() const
{
    return valid() ? format("%02d.%02d.%04d", day, month, year) : "";
}

Date Date::today()
{
    const std::time_t now = std::time(nullptr);
    std::tm tm{};
    localtime_r(&now, &tm);
    return Date{tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday};
}

Date Date::parse(const std::string &text)
{
    int a = 0, b = 0, c = 0, end = 0;
    const char *s = text.c_str();
    const int length = static_cast<int>(text.size());
    Date d;
    if (std::sscanf(s, " %4d-%2d-%2d %n", &a, &b, &c, &end) == 3 &&
        end == length)
        d = Date{a, b, c};
    else if (end = 0,
             std::sscanf(s, " %2d. %2d. %4d %n", &c, &b, &a, &end) == 3 &&
                 end == length)
        d = Date{a, b, c};
    else if (end = 0, std::sscanf(s, " %2d. %2d. %n", &c, &b, &end) == 2 &&
                          end == length)
        d = Date{today().year, b, c};
    else if (length == 8 && std::all_of(text.begin(), text.end(), [](char ch) {
                 return std::isdigit(static_cast<unsigned char>(ch));
             }) &&
             std::sscanf(s, "%2d%2d%4d", &c, &b, &a) == 3)
        d = Date{a, b, c};
    return d.valid() ? d : Date{};
}

namespace {
constexpr int kCalendarWidth = 22, kCalendarHeight = 8;

const char *monthName(int month)
{
    static const char *const names[] = {
        "January", "February", "March",     "April",   "May",      "June",
        "July",    "August",   "September", "October", "November", "December"};
    return TVW_(names[month - 1]);
}
} // namespace

Calendar::Calendar(const TRect &bounds) : TView(bounds), date_(Date::today())
{
    options |= ofSelectable | ofFirstClick;
    eventMask |= evMouseWheel;
}

void Calendar::setDate(const Date &date)
{
    date_ = date.valid() ? date : Date::today();
    drawView();
}

void Calendar::draw()
{
    const TColorAttr normal = getColor(1)[0];
    const TColorAttr chosen = getColor((state & sfFocused) ? 3 : 4)[0];
    const TColorAttr muted = getColor(5)[0];
    const Date now = Date::today();
    const Date first{date_.year, date_.month, 1};
    const int offset = first.weekday();
    const int days = Date::daysInMonth(date_.year, date_.month);

    TDrawBuffer b;
    b.moveChar(0, ' ', normal, size.x);
    const std::string title =
        std::string(monthName(date_.month)) + " " + std::to_string(date_.year);
    b.moveStr(1, "◄", normal);
    b.moveStr(std::max((kCalendarWidth - strwidth(title)) / 2, 3), title,
              normal);
    b.moveStr(kCalendarWidth - 2, "►", normal);
    writeLine(0, 0, size.x, 1, b);

    static const char *const weekdays[] = {"Mo", "Tu", "We", "Th",
                                           "Fr", "Sa", "Su"};
    b.moveChar(0, ' ', normal, size.x);
    for (int i = 0; i < 7; ++i)
        b.moveStr(1 + i * 3, TVW_(weekdays[i]), muted);
    writeLine(0, 1, size.x, 1, b);

    for (int week = 0; week < 6; ++week) {
        b.moveChar(0, ' ', normal, size.x);
        for (int i = 0; i < 7; ++i) {
            const int day = week * 7 + i - offset + 1;
            if (day < 1 || day > days)
                continue;
            const bool isToday = Date{date_.year, date_.month, day} == now;
            const TColorAttr color = day == date_.day ? chosen : normal;
            const std::string text = (day < 10 ? " " : "") + std::to_string(day);
            b.moveStr(1 + i * 3, text, color);
            if (isToday)
                b.moveStr(i * 3, "›", muted);
        }
        writeLine(0, week + 2, size.x, 1, b);
    }
    for (int y = kCalendarHeight; y < size.y; ++y) {
        b.moveChar(0, ' ', normal, size.x);
        writeLine(0, y, size.x, 1, b);
    }
}

void Calendar::handleEvent(TEvent &event)
{
    TView::handleEvent(event);
    Date next = date_;
    bool pick = false;

    if (event.what == evKeyDown) {
        switch (event.keyDown.keyCode) {
        case kbLeft:     next = date_.addDays(-1); break;
        case kbRight:    next = date_.addDays(1); break;
        case kbUp:       next = date_.addDays(-7); break;
        case kbDown:     next = date_.addDays(7); break;
        case kbPgUp:     next = date_.addMonths(-1); break;
        case kbPgDn:     next = date_.addMonths(1); break;
        case kbCtrlPgUp: next = date_.addMonths(-12); break;
        case kbCtrlPgDn: next = date_.addMonths(12); break;
        case kbHome:     next.day = 1; break;
        case kbEnd:
            next.day = Date::daysInMonth(date_.year, date_.month);
            break;
        case kbEnter:    pick = true; break;
        default:
            if (event.keyDown.textLength != 1 ||
                std::tolower(static_cast<unsigned char>(
                    event.keyDown.text[0])) != 't')
                return;
            next = Date::today();
        }
    } else if (event.what == evMouseWheel && mouseInView(event.mouse.where)) {
        next = date_.addMonths(event.mouse.wheel == mwUp ? -1 : 1);
    } else if (event.what == evMouseDown) {
        const TPoint at = makeLocal(event.mouse.where);
        select();
        if (at.y == 0 && at.x <= 2)
            next = date_.addMonths(-1);
        else if (at.y == 0 && at.x >= kCalendarWidth - 3)
            next = date_.addMonths(1);
        else if (at.y >= 2 && at.y < kCalendarHeight && at.x >= 1) {
            const Date first{date_.year, date_.month, 1};
            const int day = (at.y - 2) * 7 + (at.x - 1) / 3 - first.weekday() + 1;
            if (day >= 1 &&
                day <= Date::daysInMonth(date_.year, date_.month)) {
                next.day = day;
                pick = true;
            }
        }
    } else
        return;

    clearEvent(event);
    date_ = next;
    drawView();
    if (pick && onPick)
        onPick(date_);
}

void Calendar::setState(ushort aState, Boolean enable)
{
    TView::setState(aState, enable);
    if (aState & sfFocused)
        drawView();
}

TPalette &Calendar::getPalette() const
{
    // List viewer slots: normal, inactive, focused, selected, divider.
    static TPalette palette("\x1A\x1A\x1B\x1C\x1D", 5);
    return palette;
}

TColorAttr Calendar::mapColor(uchar index)
{
    TColorAttr color;
    const Role role = index == 3   ? Role::ListFocused
                      : index == 4 ? Role::FieldFocused
                      : index == 5 ? Role::ListDisabled
                                   : Role::ListNormal;
    if (index >= 1 && index <= 5 && themeColor(role, color))
        return color;
    return TView::mapColor(index);
}

namespace {
// The popup of DateEdit: the calendar with hints for today and clearing.
class DatePopup : public Popup {
public:
    DatePopup(const TRect &bounds, const Date &date, bool allowEmpty)
        : Popup(bounds), allowEmpty_(allowEmpty)
    {
        calendar = new Calendar(
            TRect(1, 1, 1 + kCalendarWidth, 1 + kCalendarHeight));
        calendar->setDate(date);
        calendar->onPick = [this](const Date &d) {
            picked = d;
            endModal(cmOK);
        };
        std::string hint = TVW_("T today");
        if (allowEmpty)
            hint += std::string("  ") + TVW_("Del clear");
        insert(new Hint(TRect(1, 1 + kCalendarHeight, size.x - 1,
                              2 + kCalendarHeight),
                        hint));
        insert(calendar);
        calendar->select();
    }

    void handleEvent(TEvent &event) override
    {
        if (allowEmpty_ && event.what == evKeyDown &&
            event.keyDown.keyCode == kbDel) {
            picked = Date{};
            endModal(cmOK);
            clearEvent(event);
            return;
        }
        Popup::handleEvent(event);
    }

    Calendar *calendar;
    Date picked;

private:
    class Hint : public TView {
    public:
        Hint(const TRect &bounds, std::string text)
            : TView(bounds), text_(std::move(text))
        {
        }
        void draw() override
        {
            TDrawBuffer b;
            const TColorAttr color = getColor(0x06)[0];
            b.moveChar(0, ' ', color, size.x);
            b.moveStr(1, text_, color);
            writeLine(0, 0, size.x, 1, b);
        }

    private:
        std::string text_;
    };

    bool allowEmpty_;
};
} // namespace

DateEdit::DateEdit(const TRect &bounds) : LineEdit(bounds, 16) {}

Date DateEdit::date() const
{
    if (std::strcmp(data, date_.toDisplay().c_str()) == 0)
        return date_;
    const Date typed = Date::parse(data);
    if (typed.valid() || (data[0] == '\0' && allowEmpty))
        return typed;
    return date_;
}

void DateEdit::setDate(const Date &date)
{
    date_ = date.valid() ? date : Date{};
    replaceText(date_.toDisplay());
}

void DateEdit::apply(const Date &date)
{
    const bool changed = date != date_;
    setDate(date);
    if (changed) {
        if (onChange)
            onChange(date_);
        notifyOwner();
    }
}

void DateEdit::commit()
{
    apply(date());
}

void DateEdit::open()
{
    TGroup *group = Popup::host();
    if (!group)
        return;
    commit();
    const TRect bounds = placePopup(
        Popup::anchorOf(*this),
        TPoint{kCalendarWidth + 2, kCalendarHeight + 3}, group->size);
    DatePopup *popup = new DatePopup(bounds, date_, allowEmpty);
    const bool accepted = popup->exec() == cmOK;
    const Date picked = popup->picked;
    TObject::destroy(popup);
    if (accepted) {
        apply(picked);
        selectAll(True);
    }
}

void DateEdit::draw()
{
    TInputLine::draw();
    overlay(size.x - 1, "▼");
}

void DateEdit::handleEvent(TEvent &event)
{
    if (event.what == evKeyDown) {
        switch (event.keyDown.keyCode) {
        case kbAltDown:
            open();
            clearEvent(event);
            return;
        case kbUp:
        case kbDown: {
            const Date current = date();
            apply(current.valid()
                      ? current.addDays(event.keyDown.keyCode == kbUp ? 1 : -1)
                      : Date::today());
            selectAll(True);
            clearEvent(event);
            return;
        }
        case kbEnter:
            commit();
            return; // left to the dialog's default button
        }
    } else if (event.what == evMouseDown &&
               makeLocal(event.mouse.where).x == size.x - 1) {
        select();
        open();
        clearEvent(event);
        return;
    }
    LineEdit::handleEvent(event);
}

void DateEdit::setState(ushort aState, Boolean enable)
{
    LineEdit::setState(aState, enable);
    if ((aState & sfFocused) && !enable)
        commit();
}

TimeEdit::TimeEdit(const TRect &bounds) : LineEdit(bounds, 8) {}

int TimeEdit::parse(const std::string &text)
{
    int h = 0, m = 0, end = 0;
    const char *s = text.c_str();
    const int length = static_cast<int>(text.size());
    const bool digits =
        length > 0 && std::all_of(text.begin(), text.end(), [](char c) {
            return std::isdigit(static_cast<unsigned char>(c));
        });
    if (std::sscanf(s, " %2d:%2d %n", &h, &m, &end) == 2 && end == length) {
    } else if (digits && length <= 2) {
        h = std::stoi(text);
        m = 0;
    } else if (digits && length <= 4) {
        h = std::stoi(text) / 100;
        m = std::stoi(text) % 100;
    } else
        return -1;
    return h >= 0 && h < 24 && m >= 0 && m < 60 ? h * 60 + m : -1;
}

int TimeEdit::minutes() const
{
    if (data[0] == '\0')
        return -1;
    const int typed = parse(data);
    return typed >= 0 ? typed : minutes_;
}

void TimeEdit::setMinutes(int minutes)
{
    minutes_ = minutes >= 0 && minutes < 24 * 60 ? minutes : -1;
    replaceText(minutes_ < 0
                    ? std::string()
                    : format("%02d:%02d", minutes_ / 60, minutes_ % 60, 0));
}

void TimeEdit::apply(int minutes)
{
    const int old = minutes_;
    setMinutes(minutes);
    if (minutes_ != old) {
        if (onChange)
            onChange(minutes_);
        notifyOwner();
    }
}

void TimeEdit::commit()
{
    apply(minutes());
}

void TimeEdit::handleEvent(TEvent &event)
{
    if (event.what == evKeyDown) {
        const ushort key = event.keyDown.keyCode;
        if (key == kbUp || key == kbDown) {
            const int cursor = curPos;
            // A freshly focused field has everything selected: change minutes
            // only when the cursor was put behind the colon on purpose.
            const bool whole = selStart == 0 && selEnd > 0 &&
                               selEnd == static_cast<int>(std::strlen(data));
            const int unit = !whole && cursor > 2 ? 1 : 60;
            const int now = minutes();
            const int delta = key == kbUp ? unit : -unit;
            apply(now < 0 ? 0 : (now + delta + 24 * 60) % (24 * 60));
            curPos = unit == 1 ? 5 : 2;
            drawView();
            clearEvent(event);
            return;
        }
        if (key == kbEnter) {
            commit();
            return;
        }
    }
    LineEdit::handleEvent(event);
}

void TimeEdit::setState(ushort aState, Boolean enable)
{
    LineEdit::setState(aState, enable);
    if ((aState & sfFocused) && !enable)
        commit();
}

} // namespace tvw
