#define Uses_TButton
#define Uses_TLabel
#define Uses_TStatusLine
#define Uses_TStatusDef
#define Uses_TStatusItem
#define Uses_MsgBox
#define Uses_TMenu
#define Uses_TMenuItem
#include <tvwidgets/tvwidgets.h>

#include <libintl.h>

#include <clocale>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {

constexpr ushort cmOpenForm = 100;
constexpr ushort cmOpenMore = 101;
constexpr ushort cmNewItem = 102;
constexpr ushort cmRemoveItem = 103;
constexpr ushort cmOpenPills = 104;

TMenuItem &itemMenu()
{
    return *new TMenuItem("~N~ová položka", cmNewItem, kbNoKey) +
           *new TMenuItem("~S~mazat", cmRemoveItem, kbNoKey);
}

class NoteLine : public tvw::LineEdit {
public:
    using LineEdit::LineEdit;

    void handleEvent(TEvent &event) override
    {
        if (!tvw::contextMenu(*this, event, itemMenu))
            LineEdit::handleEvent(event);
    }
};

class MoreDialog : public TDialog {
public:
    MoreDialog()
        : TWindowInit(&TDialog::initFrame),
          TDialog(TRect(0, 0, 72, 21), "Další widgety")
    {
        options |= ofCentered;

        auto *form = new tvw::FormLayout(TRect(2, 2, 36, 12));
        auto *count = new tvw::SpinBox(TRect(0, 0, 10, 1));
        count->setRange(0, 100);
        form->addRow("~P~očet", count);
        auto *price = new tvw::DoubleSpinBox(TRect(0, 0, 14, 1));
        price->setRange(0, 100000);
        form->addRow("~C~ena", price);
        auto *date = new tvw::DateEdit(TRect(0, 0, 15, 1));
        date->setDate(tvw::Date::today());
        form->addRow("~D~atum", date);
        auto *time = new tvw::TimeEdit(TRect(0, 0, 10, 1));
        time->setMinutes(9 * 60);
        form->addRow("Č~a~s", time);
        auto *password = new tvw::PasswordLine(TRect(0, 0, 20, 1));
        form->addRow("~H~eslo", password);
        form->addRow("H~l~edat",
                     new tvw::SearchLine(TRect(0, 0, 20, 1), "hledaný text"));
        form->addRow("Po~z~námka", new NoteLine(TRect(0, 0, 20, 1)));
        insert(form);

        auto *group = new tvw::GroupBox(TRect(39, 2, 70, 12), "Volby");
        auto *active = new tvw::CheckBox(TRect(2, 1, 28, 2), "Akti~v~ní");
        active->tristate = true;
        group->add(active);
        auto *bar = new TScrollBar(TRect(28, 3, 29, 9));
        group->add(bar);
        auto *list = new tvw::CheckList(TRect(2, 3, 28, 9), bar, "Vše");
        list->setItems({{"Faktury", "1"},
                        {"Objednávky", "2"},
                        {"Sklad", "3"},
                        {"Banka", "4"},
                        {"Pokladna", "5"},
                        {"Majetek", "6"},
                        {"Mzdy", "7"}});
        group->add(list);
        insert(group);

        auto *progress = new tvw::ProgressBar(TRect(3, 13, 35, 14));
        progress->setValue(42);
        insert(progress);
        auto *busy = new tvw::ProgressBar(TRect(39, 13, 69, 14));
        busy->setIndeterminate(true);
        insert(busy);

        auto *row = new tvw::HBox(TRect(3, 16, 50, 17));
        row->add(new tvw::DropDownButton(TRect(0, 0, 12, 1), "A~k~ce",
                                         itemMenu));
        row->add(new tvw::Button(TRect(0, 0, 14, 1), "~U~ložit", cmOK,
                                 bfDefault));
        row->add(new tvw::Button(TRect(0, 0, 14, 1), "Zavřít", cmCancel));
        insert(row);
        selectNext(False);
    }

    void handleEvent(TEvent &event) override
    {
        TDialog::handleEvent(event);
        if (event.what == evCommand && (event.message.command == cmNewItem ||
                                        event.message.command == cmRemoveItem)) {
            messageBox(event.message.command == cmNewItem ? "Nová položka"
                                                          : "Smazat",
                       mfInformation | mfOKButton);
            clearEvent(event);
        }
    }
};

std::vector<tvw::Item> countries()
{
    return {{"Česko", "CZ"},     {"Slovensko", "SK"}, {"Německo", "DE"},
            {"Rakousko", "AT"},  {"Polsko", "PL"},    {"Maďarsko", "HU"},
            {"Švýcarsko", "CH"}, {"Španělsko", "ES"}, {"Itálie", "IT"},
            {"Francie", "FR"},   {"Nizozemsko", "NL"}, {"Řecko", "GR"}};
}

class FormDialog : public TDialog {
public:
    FormDialog()
        : TWindowInit(&TDialog::initFrame),
          TDialog(TRect(0, 0, 56, 16), "Formulář")
    {
        options |= ofCentered;

        auto *area = new tvw::ScrollArea(TRect(2, 2, 54, 11));
        int y = 0;
        auto field = [&](const char *label, TView *view) {
            area->add(view);
            area->content().insert(
                new TLabel(TRect(0, y, 16, y + 1), label, view));
            y += 2;
        };

        auto *country = new tvw::ComboBox(TRect(17, y, 45, y + 1));
        country->setItems(countries());
        field("~S~tát", country);

        auto *city = new tvw::EditableComboBox(TRect(17, y, 45, y + 1));
        city->setItems({{"Praha"}, {"Brno"}, {"Ostrava"}, {"Plzeň"},
                        {"Liberec"}, {"Olomouc"}, {"Žďár nad Sázavou"}});
        field("~M~ěsto", city);

        // Simulated server query.
        auto *record = new tvw::EditableComboBox(TRect(17, y, 45, y + 1));
        record->setProvider([](const std::string &query) {
            std::vector<tvw::Item> found;
            for (int i = 1; i <= 10000 && found.size() < 100; ++i) {
                const std::string name = "Záznam " + std::to_string(i);
                if (tvw::foldedContains(name, query))
                    found.emplace_back(name, std::to_string(i));
            }
            return found;
        });
        field("~Z~áznam", record);

        for (int i = 1; i <= 6; ++i) {
            auto *line = new TInputLine(TRect(17, y, 45, y + 1), 64);
            field(("Pole " + std::to_string(i)).c_str(), line);
        }

        insert(area);
        insert(new TButton(TRect(30, 13, 40, 15), "O~K~", cmOK, bfDefault));
        insert(new TButton(TRect(42, 13, 52, 15), "Zavřít", cmCancel,
                           bfNormal));
        selectNext(False);
    }
};

class PillsDialog : public TDialog {
public:
    PillsDialog()
        : TWindowInit(&TDialog::initFrame),
          TDialog(TRect(0, 0, 70, 16), "Štítky")
    {
        options |= ofCentered;

        auto *bar = new TScrollBar(TRect(66, 3, 67, 9));
        insert(bar);
        auto *topics = new tvw::PillBox(TRect(3, 3, 66, 9), bar);
        std::vector<tvw::Item> items;
        for (const char *name :
             {"AI", "AbraFlexi", "Accounting", "Advance Payments", "All-time",
              "Analytics", "Ansible", "Archive", "Automation", "Backup",
              "Balance", "Bank", "Bank Account", "Banking", "Benchmark",
              "Bulkmail", "CI", "CRM", "Cash", "Check", "Checker", "Compare",
              "Config", "Confirmation", "Contracts", "Credit", "Csas", "DNS",
              "Daily", "Debian", "Digest", "Discomp", "Document", "Domains"})
            items.emplace_back(name);
        topics->setItems(std::move(items));
        topics->setSelectedData(
            {"AI", "AbraFlexi", "Accounting", "Analytics", "Ansible",
             "Archive", "Backup", "Banking", "CRM", "Contracts", "Debian"});
        insert(new TLabel(TRect(2, 2, 20, 3), "~T~émata", topics));
        insert(topics);

        insert(new TButton(TRect(44, 12, 54, 14), "O~K~", cmOK, bfDefault));
        insert(new TButton(TRect(56, 12, 66, 14), "Zavřít", cmCancel,
                           bfNormal));
        selectNext(False);
    }
};

class Gallery : public TApplication {
public:
    Gallery()
        : TProgInit(&Gallery::initStatusLine, &TApplication::initMenuBar,
                    &TApplication::initDeskTop)
    {
    }

    static TStatusLine *initStatusLine(TRect r)
    {
        r.a.y = r.b.y - 1;
        return new TStatusLine(
            r, *new TStatusDef(0, 0xFFFF) +
                   *new TStatusItem("~F2~ Formulář", kbF2, cmOpenForm) +
                   *new TStatusItem("~F3~ Další", kbF3, cmOpenMore) +
                   *new TStatusItem("~F4~ Štítky", kbF4, cmOpenPills) +
                   *new TStatusItem("~Alt-X~ Konec", kbAltX, cmQuit));
    }

    void handleEvent(TEvent &event) override
    {
        TApplication::handleEvent(event);
        if (event.what == evCommand && event.message.command == cmOpenForm) {
            openForm();
            clearEvent(event);
        } else if (event.what == evCommand &&
                   event.message.command == cmOpenMore) {
            auto *dialog = new MoreDialog();
            deskTop->execView(dialog);
            TObject::destroy(dialog);
            clearEvent(event);
        } else if (event.what == evCommand &&
                   event.message.command == cmOpenPills) {
            auto *dialog = new PillsDialog();
            deskTop->execView(dialog);
            TObject::destroy(dialog);
            clearEvent(event);
        }
    }

    void openForm()
    {
        auto *dialog = new FormDialog();
        deskTop->execView(dialog);
        TObject::destroy(dialog);
    }
};

} // namespace

int main(int argc, char **argv)
{
    std::setlocale(LC_ALL, "");
    // For running from the build directory.
    if (const char *dir = std::getenv("TVWIDGETS_LOCALEDIR"))
        bindtextdomain("tvision-widgets", dir);
    Gallery app;
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], "--dark") == 0)
            tvw::setTheme(tvw::ThemeMode::Dark);
    app.openForm();
    app.run();
    app.shutDown();
    return 0;
}
