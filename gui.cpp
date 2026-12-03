#include "guestbook.h"
#include "hotelbook.h"
#include <QtWidgets>
#include <QDate>
#include <functional>
#include <stdexcept>

QString text(const std::string& value)
{
    return QString::fromUtf8(value.c_str());
}

std::string bytes(const QString& value)
{
    return value.toUtf8().toStdString();
}

class window : public QMainWindow
{
    guestbook guests{"guests.txt"};
    hotelbook hotel{"hotel.txt"};
    QTableWidget *guestTable, *roomTable, *stayTable;
    QLineEdit* search;
    QComboBox *roomFilter, *stayFilter;
    QLabel *guestCount, *roomCount, *occupiedCount, *peopleCount;

    void action(const std::function<void()>& operation)
    {
        try {
            operation();
            refresh();
            statusBar()->showMessage("Данные актуальны", 3000);
        } catch (const std::exception& error) {
            QMessageBox::warning(this, "Ошибка", text(error.what()));
        }
    }

    QTableWidget* table(const QStringList& headers)
    {
        auto* result = new QTableWidget(0, headers.size());
        result->setHorizontalHeaderLabels(headers);
        result->setSelectionBehavior(QAbstractItemView::SelectRows);
        result->setSelectionMode(QAbstractItemView::SingleSelection);
        result->setEditTriggers(QAbstractItemView::NoEditTriggers);
        result->setAlternatingRowColors(true);
        result->verticalHeader()->hide();
        result->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        result->horizontalHeader()->setStretchLastSection(true);
        return result;
    }

    void row(QTableWidget* table, const QStringList& values)
    {
        int index = table->rowCount();
        table->insertRow(index);
        for (int i = 0; i < values.size(); ++i)
            table->setItem(index, i, new QTableWidgetItem(values[i]));
    }

    int selected(QTableWidget* table, int column = 0)
    {
        int index = table->currentRow();
        if (index < 0 || !table->item(index, column))
            throw std::invalid_argument("Сначала выберите строку в таблице.");
        return table->item(index, column)->text().toInt();
    }

    void button(QHBoxLayout* layout, const QString& title, const std::function<void()>& operation)
    {
        auto* item = new QPushButton(title);
        layout->addWidget(item);
        connect(item, &QPushButton::clicked, this, [this, operation] { action(operation); });
    }

    bool form(QDialog& dialog, QFormLayout* layout)
    {
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
        buttons->button(QDialogButtonBox::Save)->setText("Сохранить");
        buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
        layout->addRow(buttons);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        dialog.setMinimumWidth(420);
        return dialog.exec() == QDialog::Accepted;
    }

    void guestDialog(bool edit)
    {
        guest person;
        if (edit) {
            auto* old = guests.findById(selected(guestTable));
            if (!old) throw std::invalid_argument("Гость не найден.");
            person = *old;
        }
        QDialog dialog(this);
        dialog.setWindowTitle(edit ? "Редактирование гостя" : "Регистрация гостя");
        auto* layout = new QFormLayout(&dialog);
        QLineEdit *name = new QLineEdit(text(person.fullName)), *document = new QLineEdit(text(person.document)),
                  *phone = new QLineEdit(text(person.phone)), *birth = new QLineEdit(text(person.birthDate)),
                  *country = new QLineEdit(text(person.citizenship)), *note = new QLineEdit(text(person.note));
        birth->setPlaceholderText("ДД.ММ.ГГГГ");
        layout->addRow("ФИО", name);
        layout->addRow("Документ", document);
        layout->addRow("Телефон", phone);
        layout->addRow("Дата рождения", birth);
        layout->addRow("Гражданство", country);
        layout->addRow("Примечание", note);
        if (!form(dialog, layout)) return;
        person.fullName = bytes(name->text().trimmed());
        person.document = bytes(document->text().trimmed());
        person.phone = bytes(phone->text().trimmed());
        person.birthDate = bytes(birth->text().trimmed());
        person.citizenship = bytes(country->text().trimmed());
        person.note = bytes(note->text());
        if (edit) guests.edit(person.id, person);
        else guests.add(person);
    }

    void roomDialog()
    {
        QDialog dialog(this);
        dialog.setWindowTitle("Добавление номера");
        auto* layout = new QFormLayout(&dialog);
        auto* number = new QSpinBox;
        number->setRange(1, 999999);
        auto* type = new QLineEdit;
        auto* capacity = new QSpinBox;
        capacity->setRange(1, 1000);
        auto* price = new QDoubleSpinBox;
        price->setRange(0.01, 100000000);
        price->setValue(2500);
        layout->addRow("Номер", number);
        layout->addRow("Тип", type);
        layout->addRow("Вместимость", capacity);
        layout->addRow("Цена за сутки, руб.", price);
        if (form(dialog, layout))
            hotel.addRoom({number->value(), bytes(type->text().trimmed()), capacity->value(), price->value(), true});
    }

    QDateEdit* dateInput(const QDate& date)
    {
        auto* input = new QDateEdit(date);
        input->setDisplayFormat("dd.MM.yyyy");
        input->setCalendarPopup(true);
        return input;
    }

    void checkIn()
    {
        QDialog dialog(this);
        dialog.setWindowTitle("Заселение");
        auto* layout = new QFormLayout(&dialog);
        auto* person = new QComboBox(&dialog);
        auto* place = new QComboBox(&dialog);
        for (const auto& item : guests.all())
            if (!hotel.activeGuest(item.id)) person->addItem(QString::number(item.id) + " — " + text(item.fullName), item.id);
        for (const auto& item : hotel.allRooms())
            if (item.available && !hotel.activeRoom(item.number)) place->addItem(QString::number(item.number) + " — " + text(item.type), item.number);
        if (!person->count() || !place->count())
            throw std::invalid_argument("Нужны зарегистрированный свободный гость и свободный номер.");
        auto* start = dateInput(QDate::currentDate());
        auto* end = dateInput(QDate::currentDate().addDays(1));
        auto* people = new QSpinBox;
        auto updateCapacity = [this, place, people] {
            const auto* item = hotel.findRoom(place->currentData().toInt());
            people->setRange(1, item ? item->capacity : 1);
        };
        connect(place, qOverload<int>(&QComboBox::currentIndexChanged), &dialog, [updateCapacity](int) { updateCapacity(); });
        updateCapacity();
        layout->addRow("Гость", person);
        layout->addRow("Номер", place);
        layout->addRow("Заезд", start);
        layout->addRow("Плановый выезд", end);
        layout->addRow("Количество человек", people);
        if (form(dialog, layout))
            hotel.checkIn(guests, {person->currentData().toInt(), place->currentData().toInt(), bytes(start->date().toString("dd.MM.yyyy")), bytes(end->date().toString("dd.MM.yyyy")), people->value(), true, {}});
    }

    void changeStay(bool extend)
    {
        int index = stayTable->currentRow();
        if (index < 0 || stayTable->item(index, 6)->text() != "Проживает")
            throw std::invalid_argument("Выберите активное проживание.");
        int number = selected(stayTable, 2);
        const auto* item = hotel.activeRoom(number);
        if (!item) throw std::invalid_argument("Активное проживание не найдено.");
        QDialog dialog(this);
        dialog.setWindowTitle(extend ? "Продление проживания" : "Оформление выезда");
        auto* layout = new QFormLayout(&dialog);
        auto* date = dateInput(extend ? QDate::fromString(text(item->checkOut), "dd.MM.yyyy").addDays(1) : QDate::currentDate());
        layout->addRow(extend ? "Новая дата выезда" : "Фактический выезд", date);
        if (!form(dialog, layout)) return;
        auto value = bytes(date->date().toString("dd.MM.yyyy"));
        if (extend) hotel.extend(number, value);
        else hotel.checkOut(number, value);
    }

    void refresh()
    {
        guestTable->setRowCount(0);
        roomTable->setRowCount(0);
        stayTable->setRowCount(0);
        const QString query = search->text().trimmed();
        int occupied = 0, people = 0, free = 0;
        for (const auto& item : guests.all()) {
            const auto* current = hotel.activeGuest(item.id);
            QString number = current ? QString::number(current->roomNumber) : QString();
            if (!query.isEmpty() && !text(item.fullName).contains(query, Qt::CaseInsensitive) && !text(item.phone).contains(query) && !text(item.document).contains(query, Qt::CaseInsensitive) && number != query) continue;
            row(guestTable, {QString::number(item.id), text(item.fullName), text(item.document), text(item.phone), text(item.birthDate), text(item.citizenship), text(item.note), number.isEmpty() ? "—" : number});
        }
        for (const auto& item : hotel.allRooms()) {
            QString state = text(hotel.status(item));
            if (state == "свободен") ++free;
            if (state == "занят") ++occupied;
            if (roomFilter->currentIndex() && state != roomFilter->currentText()) continue;
            row(roomTable, {QString::number(item.number), text(item.type), QString::number(item.capacity), QString::number(item.price, 'f', 2), state});
            roomTable->item(roomTable->rowCount()-1, 4)->setForeground(QBrush(QColor(state == "свободен" ? "#237a51" : state == "занят" ? "#a65c12" : "#64748b")));
        }
        for (const auto& item : hotel.allStays()) {
            if (item.active) people += item.people;
            if ((stayFilter->currentIndex() == 1 && !item.active) || (stayFilter->currentIndex() == 2 && item.active)) continue;
            const auto* person = guests.findById(item.guestId);
            row(stayTable, {QString::number(item.guestId), person ? text(person->fullName) : "Карточка удалена", QString::number(item.roomNumber), text(item.checkIn), text(item.checkOut), QString::number(item.people), item.active ? "Проживает" : "Выехал", text(item.actualCheckOut)});
        }
        guestCount->setText(QString::number(static_cast<qulonglong>(guests.all().size())));
        roomCount->setText(QString::number(free));
        occupiedCount->setText(QString::number(occupied));
        peopleCount->setText(QString::number(people));
    }

    QLabel* metric(QHBoxLayout* layout, const QString& title)
    {
        auto* frame = new QFrame;
        frame->setObjectName("metric");
        auto* column = new QVBoxLayout(frame);
        column->addWidget(new QLabel(title));
        auto* number = new QLabel;
        number->setObjectName("value");
        column->addWidget(number);
        layout->addWidget(frame);
        return number;
    }

public:
    window()
    {
        guests.load();
        hotel.load(guests);
        setWindowTitle("Hotel Admin — администрирование отеля");
        resize(1160, 720);
        auto* central = new QWidget;
        setCentralWidget(central);
        auto* root = new QVBoxLayout(central);
        root->setContentsMargins(24, 20, 24, 20);
        root->setSpacing(16);
        auto* heading = new QLabel("Hotel Admin");
        heading->setObjectName("heading");
        root->addWidget(heading);
        root->addWidget(new QLabel("Управление гостями, номерным фондом и проживанием"));
        auto* metrics = new QHBoxLayout;
        root->addLayout(metrics);
        guestCount = metric(metrics, "Всего гостей");
        roomCount = metric(metrics, "Свободные номера");
        occupiedCount = metric(metrics, "Занятые номера");
        peopleCount = metric(metrics, "Проживает человек");
        auto* tabs = new QTabWidget;
        root->addWidget(tabs, 1);
        auto* guestPage = new QWidget;
        auto* guestLayout = new QVBoxLayout(guestPage);
        auto* guestBar = new QHBoxLayout;
        guestLayout->addLayout(guestBar);
        search = new QLineEdit;
        search->setPlaceholderText("ФИО, телефон, документ или номер комнаты");
        guestBar->addWidget(search, 1);
        button(guestBar, "Добавить", [this] { guestDialog(false); });
        button(guestBar, "Изменить", [this] { guestDialog(true); });
        button(guestBar, "Удалить", [this] {
            int id = selected(guestTable);
            if (hotel.activeGuest(id)) throw std::invalid_argument("Сначала оформите выезд гостя.");
            if (QMessageBox::question(this, "Удаление", "Удалить выбранного гостя?", QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes) guests.remove(id);
        });
        guestTable = table({"ID", "ФИО", "Документ", "Телефон", "Дата рождения", "Гражданство", "Примечание", "Номер"});
        guestLayout->addWidget(guestTable);
        tabs->addTab(guestPage, "Гости");
        auto* roomPage = new QWidget;
        auto* roomLayout = new QVBoxLayout(roomPage);
        auto* roomBar = new QHBoxLayout;
        roomLayout->addLayout(roomBar);
        roomFilter = new QComboBox;
        roomFilter->addItems({"Все номера", "свободен", "занят", "недоступен"});
        roomBar->addWidget(roomFilter);
        roomBar->addStretch();
        button(roomBar, "Добавить номер", [this] { roomDialog(); });
        button(roomBar, "Изменить доступность", [this] {
            int number = selected(roomTable);
            const auto* item = hotel.findRoom(number);
            if (!item) throw std::invalid_argument("Номер не найден.");
            hotel.setAvailable(number, !item->available);
        });
        roomTable = table({"Номер", "Тип", "Мест", "Цена за сутки, руб.", "Статус"});
        roomLayout->addWidget(roomTable);
        tabs->addTab(roomPage, "Номера");
        auto* stayPage = new QWidget;
        auto* stayLayout = new QVBoxLayout(stayPage);
        auto* stayBar = new QHBoxLayout;
        stayLayout->addLayout(stayBar);
        stayFilter = new QComboBox;
        stayFilter->addItems({"Вся история", "Проживают", "Выехали"});
        stayBar->addWidget(stayFilter);
        stayBar->addStretch();
        button(stayBar, "Заселить", [this] { checkIn(); });
        button(stayBar, "Продлить", [this] { changeStay(true); });
        button(stayBar, "Оформить выезд", [this] { changeStay(false); });
        stayTable = table({"ID гостя", "ФИО", "Номер", "Заезд", "Плановый выезд", "Человек", "Статус", "Фактический выезд"});
        stayLayout->addWidget(stayTable);
        tabs->addTab(stayPage, "Проживание");
        connect(search, &QLineEdit::textChanged, this, [this] { refresh(); });
        connect(roomFilter, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { refresh(); });
        connect(stayFilter, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { refresh(); });
        setStyleSheet(R"(
            QMainWindow, QDialog { background: #f0f4f8; }
            QWidget { color: #172b42; font-size: 13px; }
            QLabel#heading { font-size: 32px; font-weight: bold; color: #123355; }
            QFrame#metric { background: white; border: 1px solid #d6e0ea; border-radius: 10px; }
            QLabel#value { font-size: 27px; font-weight: bold; color: #176b9b; }
            QPushButton { background: #176b9b; color: white; padding: 9px 14px; border: 0; border-radius: 5px; }
            QPushButton:hover { background: #12547a; }
            QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit { background: white; border: 1px solid #bccbda; border-radius: 5px; padding: 7px; }
            QTabWidget::pane { background: white; border: 1px solid #d6e0ea; }
            QTabBar::tab { background: #e2eaf2; padding: 10px 24px; }
            QTabBar::tab:selected { background: white; color: #176b9b; font-weight: bold; }
            QTableWidget { background: white; alternate-background-color: #f4f7fa; gridline-color: #e2e8f0; selection-background-color: #cde5f4; selection-color: #172b42; }
            QHeaderView::section { background: #e7eef5; padding: 9px; border: 0; font-weight: bold; }
        )");
        refresh();
        statusBar()->showMessage("Данные сохраняются автоматически");
    }
};

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    try {
        window mainWindow;
        mainWindow.show();
        return app.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Ошибка запуска", text(error.what()));
        return 1;
    }
}
