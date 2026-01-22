#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>
#include <QStringList>
#include <algorithm>

namespace {

// contains без регистра
static bool containsCI(const QString& haystack, const QString& needle) {
    return haystack.toLower().contains(needle.toLower());
}

// Извлечение ID из строки формата "[123] ..."
static int extractIdFromBracketPrefix(const QString& text) {
    // ожидаем: "[<число>] ..."
    if (!text.startsWith('[')) return -1;
    const int close = text.indexOf(']');
    if (close <= 1) return -1;
    bool ok = false;
    const int id = text.mid(1, close - 1).toInt(&ok);
    return ok ? id : -1;
}

} // namespace

// ===== MainWindow =====

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , model(new QStandardItemModel(this))
{
    ui->setupUi(this);

    ui->tableViewMain->setModel(model);
    setupCommonTableView();

    // Инициализируем тестовые данные (через store)
    if (store.books.isEmpty() && store.readers.isEmpty() && store.loans.isEmpty()) {
        Book b1; b1.title = "Война и мир"; b1.author = "Л. Н. Толстой"; b1.year = 1869; b1.isbn = "978-5-389-07435-4"; b1.total = 3;
        Book b2; b2.title = "Преступление и наказание"; b2.author = "Ф. М. Достоевский"; b2.year = 1866; b2.isbn = "978-5-389-01686-6"; b2.total = 2;
        Book b3; b3.title = "Мастер и Маргарита"; b3.author = "М. А. Булгаков"; b3.year = 1967; b3.isbn = "978-5-389-05018-1"; b3.total = 5;

        store.addBook(b1);
        store.addBook(b2);
        store.addBook(b3);

        Reader r1; r1.fullName = "Иванов Иван Иванович"; r1.contact = "ivanov@mail.ru"; r1.blocked = false;
        Reader r2; r2.fullName = "Петров Пётр Петрович"; r2.contact = "+7 900 000-00-00"; r2.blocked = false;
        Reader r3; r3.fullName = "Сидорова Анна Сергеевна"; r3.contact = "anna@mail.ru"; r3.blocked = true;

        store.addReader(r1);
        store.addReader(r2);
        store.addReader(r3);
    }

    setMode(Mode::Books);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupCommonTableView()
{
    ui->tableViewMain->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableViewMain->setSelectionMode(QAbstractItemView::SingleSelection);
    ui->tableViewMain->setEditTriggers(QAbstractItemView::NoEditTriggers);

    ui->tableViewMain->verticalHeader()->setVisible(false);
    ui->tableViewMain->horizontalHeader()->setStretchLastSection(true);
    ui->tableViewMain->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
}

void MainWindow::setMode(Mode mode)
{
    currentMode = mode;

    // Сброс поиска при переключении режима
    ui->lineEditSearch->clear();

    refreshForCurrentMode();
    updateUiForMode();
}

void MainWindow::updateUiForMode()
{
    ui->comboBoxSearchField->clear();

    // По умолчанию кнопки доступны (в твоей логике так и было)
    ui->pushButtonAdd->setEnabled(true);
    ui->pushButtonEdit->setEnabled(true);
    ui->pushButtonDelete->setEnabled(true);
    ui->pushButtonRefresh->setEnabled(true);

    // Контекстные подписи кнопок
    ui->pushButtonRefresh->setText("Обновить");

    switch (currentMode) {
    case Mode::Books:
        ui->comboBoxSearchField->addItems({"Название", "Автор", "ISBN"});
        ui->pushButtonAdd->setText("Добавить");
        ui->pushButtonEdit->setText("Изменить");
        ui->pushButtonDelete->setText("Удалить");
        break;

    case Mode::Readers:
        ui->comboBoxSearchField->addItems({"ФИО", "Контакт", "Статус"});
        ui->pushButtonAdd->setText("Добавить");
        ui->pushButtonEdit->setText("Изменить");
        ui->pushButtonDelete->setText("Удалить");
        break;

    case Mode::LoansActive:
    case Mode::LoansAll:
        ui->comboBoxSearchField->addItems({"Книга", "Читатель", "Статус"});
        ui->pushButtonAdd->setText("Выдать");
        ui->pushButtonEdit->setText("Вернуть");
        ui->pushButtonDelete->setText("Удалить выдачу");
        break;
    }
}

// ===== Отрисовка таблиц =====

void MainWindow::showBooks()
{
    model->clear();
    model->setColumnCount(7);
    model->setHorizontalHeaderLabels({"ID", "Название", "Автор", "Год", "ISBN", "Всего", "Доступно"});

    for (int row = 0; row < store.books.size(); ++row) {
        const auto &b = store.books[row];
        model->insertRow(row);

        model->setItem(row, 0, new QStandardItem(QString::number(b.id)));
        model->setItem(row, 1, new QStandardItem(b.title));
        model->setItem(row, 2, new QStandardItem(b.author));
        model->setItem(row, 3, new QStandardItem(QString::number(b.year)));
        model->setItem(row, 4, new QStandardItem(b.isbn));
        model->setItem(row, 5, new QStandardItem(QString::number(b.total)));
        model->setItem(row, 6, new QStandardItem(QString::number(b.available)));
    }
}

void MainWindow::showReaders()
{
    model->clear();
    model->setColumnCount(4);
    model->setHorizontalHeaderLabels({"ID", "ФИО", "Контакт", "Статус"});

    for (int row = 0; row < store.readers.size(); ++row) {
        const auto &r = store.readers[row];
        model->insertRow(row);

        model->setItem(row, 0, new QStandardItem(QString::number(r.id)));
        model->setItem(row, 1, new QStandardItem(r.fullName));
        model->setItem(row, 2, new QStandardItem(r.contact));
        model->setItem(row, 3, new QStandardItem(LibraryStore::readerStatusText(r.blocked)));
    }
}

void MainWindow::showLoans(bool onlyActive)
{
    model->clear();
    model->setColumnCount(7);
    model->setHorizontalHeaderLabels({"ID", "Книга", "Читатель", "Выдано", "Срок", "Возврат", "Статус"});

    int row = 0;
    for (const auto &l : store.loans) {
        const bool isActive = !l.returnDate.isValid();
        if (onlyActive && !isActive) continue;

        const Book* b = nullptr;
        const Reader* r = nullptr;

        for (const auto &bb : store.books) if (bb.id == l.bookId) { b = &bb; break; }
        for (const auto &rr : store.readers) if (rr.id == l.readerId) { r = &rr; break; }

        const QString bookText = b ? b->title : QString("BookId=%1").arg(l.bookId);
        const QString readerText = r ? r->fullName : QString("ReaderId=%1").arg(l.readerId);

        model->insertRow(row);
        model->setItem(row, 0, new QStandardItem(QString::number(l.id)));
        model->setItem(row, 1, new QStandardItem(bookText));
        model->setItem(row, 2, new QStandardItem(readerText));
        model->setItem(row, 3, new QStandardItem(l.issueDate.toString("yyyy-MM-dd")));
        model->setItem(row, 4, new QStandardItem(l.dueDate.toString("yyyy-MM-dd")));
        model->setItem(row, 5, new QStandardItem(l.returnDate.isValid() ? l.returnDate.toString("yyyy-MM-dd") : "-"));
        model->setItem(row, 6, new QStandardItem(LibraryStore::loanStatusText(l)));

        ++row;
    }
}

// ===== Выбор строки/ID =====

int MainWindow::selectedRow() const
{
    const auto idx = ui->tableViewMain->currentIndex();
    if (!idx.isValid()) return -1;
    return idx.row();
}

int MainWindow::idFromRow(int row) const
{
    if (row < 0) return -1;
    auto *item = model->item(row, 0);
    if (!item) return -1;
    return item->text().toInt();
}

// ===== CRUD по текущему режиму =====

void MainWindow::addItemForCurrentMode()
{
    switch (currentMode) {
    case Mode::Books: {
        bool ok = false;

        const QString title = QInputDialog::getText(this, "Добавить книгу", "Название:", QLineEdit::Normal, "", &ok);
        if (!ok || title.trimmed().isEmpty()) return;

        const QString author = QInputDialog::getText(this, "Добавить книгу", "Автор:", QLineEdit::Normal, "", &ok);
        if (!ok || author.trimmed().isEmpty()) return;

        const int year = QInputDialog::getInt(this, "Добавить книгу", "Год:", 2000, 0, 3000, 1, &ok);
        if (!ok) return;

        const QString isbn = QInputDialog::getText(this, "Добавить книгу", "ISBN:", QLineEdit::Normal, "", &ok);
        if (!ok) return;

        const int total = QInputDialog::getInt(this, "Добавить книгу", "Количество экземпляров:", 1, 1, 100000, 1, &ok);
        if (!ok) return;

        Book b;
        b.title = title.trimmed();
        b.author = author.trimmed();
        b.year = year;
        b.isbn = isbn.trimmed();
        b.total = total;

        store.addBook(b);
        refreshForCurrentMode();
        break;
    }

    case Mode::Readers: {
        bool ok = false;

        const QString fullName = QInputDialog::getText(this, "Добавить читателя", "ФИО:", QLineEdit::Normal, "", &ok);
        if (!ok || fullName.trimmed().isEmpty()) return;

        const QString contact = QInputDialog::getText(this, "Добавить читателя", "Контакт (тел/почта):", QLineEdit::Normal, "", &ok);
        if (!ok) return;

        const QStringList statuses = {"Активен", "Заблокирован"};
        const QString status = QInputDialog::getItem(this, "Добавить читателя", "Статус:", statuses, 0, false, &ok);
        if (!ok) return;

        Reader r;
        r.fullName = fullName.trimmed();
        r.contact = contact.trimmed();
        r.blocked = (status == "Заблокирован");

        store.addReader(r);
        refreshForCurrentMode();
        break;
    }

    case Mode::LoansActive:
    case Mode::LoansAll:
        // Добавление в режиме выдач = "выдать книгу"
        on_actionLoanIssue_triggered();
        break;
    }
}

void MainWindow::editItemForCurrentMode()
{
    const int row = selectedRow();
    if (row < 0) {
        QMessageBox::information(this, "Изменить", "Выберите строку в таблице.");
        return;
    }
    const int id = idFromRow(row);

    switch (currentMode) {
    case Mode::Books: {
        Book* b = store.findBookById(id);
        if (!b) return;

        bool ok = false;
        const QString title = QInputDialog::getText(this, "Изменить книгу", "Название:", QLineEdit::Normal, b->title, &ok);
        if (!ok || title.trimmed().isEmpty()) return;

        const QString author = QInputDialog::getText(this, "Изменить книгу", "Автор:", QLineEdit::Normal, b->author, &ok);
        if (!ok || author.trimmed().isEmpty()) return;

        const int year = QInputDialog::getInt(this, "Изменить книгу", "Год:", b->year, 0, 3000, 1, &ok);
        if (!ok) return;

        const QString isbn = QInputDialog::getText(this, "Изменить книгу", "ISBN:", QLineEdit::Normal, b->isbn, &ok);
        if (!ok) return;

        const int total = QInputDialog::getInt(this, "Изменить книгу", "Всего экземпляров:", b->total, 1, 100000, 1, &ok);
        if (!ok) return;

        const int issued = b->total - b->available;
        if (total < issued) {
            QMessageBox::warning(this, "Ошибка", "Нельзя установить 'Всего' меньше количества выданных экземпляров.");
            return;
        }

        b->title = title.trimmed();
        b->author = author.trimmed();
        b->year = year;
        b->isbn = isbn.trimmed();
        b->total = total;
        b->available = total - issued;

        refreshForCurrentMode();
        break;
    }

    case Mode::Readers: {
        Reader* r = store.findReaderById(id);
        if (!r) return;

        bool ok = false;
        const QString fullName = QInputDialog::getText(this, "Изменить читателя", "ФИО:", QLineEdit::Normal, r->fullName, &ok);
        if (!ok || fullName.trimmed().isEmpty()) return;

        const QString contact = QInputDialog::getText(this, "Изменить читателя", "Контакт:", QLineEdit::Normal, r->contact, &ok);
        if (!ok) return;

        const QStringList statuses = {"Активен", "Заблокирован"};
        const QString status = QInputDialog::getItem(this, "Изменить читателя", "Статус:", statuses, r->blocked ? 1 : 0, false, &ok);
        if (!ok) return;

        r->fullName = fullName.trimmed();
        r->contact = contact.trimmed();
        r->blocked = (status == "Заблокирован");

        refreshForCurrentMode();
        break;
    }

    case Mode::LoansActive:
    case Mode::LoansAll: {
        // "Изменить" в выдачах = "вернуть"
        Loan* l = store.findLoanById(id);
        if (!l) return;

        if (l->returnDate.isValid()) {
            QMessageBox::information(this, "Вернуть", "Эта выдача уже закрыта (книга возвращена).");
            return;
        }

        if (!store.returnLoan(id)) {
            QMessageBox::warning(this, "Ошибка", "Не удалось вернуть книгу.");
            return;
        }

        refreshForCurrentMode();
        break;
    }
    }
}

void MainWindow::deleteItemForCurrentMode()
{
    const int row = selectedRow();
    if (row < 0) {
        QMessageBox::information(this, "Удалить", "Выберите строку в таблице.");
        return;
    }
    const int id = idFromRow(row);

    if (QMessageBox::question(this, "Подтверждение", "Удалить выбранную запись?") != QMessageBox::Yes)
        return;

    switch (currentMode) {
    case Mode::Books: {
        if (!store.removeBook(id)) {
            QMessageBox::warning(this, "Нельзя удалить",
                                 "Нельзя удалить книгу, пока есть активные выдачи по этой книге.");
            return;
        }
        refreshForCurrentMode();
        break;
    }

    case Mode::Readers: {
        if (!store.removeReader(id)) {
            QMessageBox::warning(this, "Нельзя удалить",
                                 "Нельзя удалить читателя, пока есть активные выдачи на этого читателя.");
            return;
        }
        refreshForCurrentMode();
        break;
    }

    case Mode::LoansActive:
    case Mode::LoansAll: {
        if (!store.removeLoan(id)) {
            QMessageBox::warning(this, "Ошибка", "Не удалось удалить выдачу.");
            return;
        }
        refreshForCurrentMode();
        break;
    }
    }
}

void MainWindow::refreshForCurrentMode()
{
    switch (currentMode) {
    case Mode::Books:
        showBooks();
        break;
    case Mode::Readers:
        showReaders();
        break;
    case Mode::LoansActive:
        showLoans(true);
        break;
    case Mode::LoansAll:
        showLoans(false);
        break;
    }

    applySearch();
}

// ===== Поиск =====

void MainWindow::applySearch()
{
    const QString query = ui->lineEditSearch->text().trimmed();

    // Исправление: пустой запрос должен возвращать полный список
    if (query.isEmpty()) {
        // Ничего не фильтруем — оставляем таблицу в состоянии текущего режима
        return;
    }

    const int field = ui->comboBoxSearchField->currentIndex();

    if (currentMode == Mode::Books) {
        model->clear();
        model->setColumnCount(7);
        model->setHorizontalHeaderLabels({"ID", "Название", "Автор", "Год", "ISBN", "Всего", "Доступно"});

        int row = 0;
        for (const auto &b : store.books) {
            bool ok = false;
            if (field == 0) ok = containsCI(b.title, query);
            else if (field == 1) ok = containsCI(b.author, query);
            else ok = containsCI(b.isbn, query);

            if (!ok) continue;

            model->insertRow(row);
            model->setItem(row, 0, new QStandardItem(QString::number(b.id)));
            model->setItem(row, 1, new QStandardItem(b.title));
            model->setItem(row, 2, new QStandardItem(b.author));
            model->setItem(row, 3, new QStandardItem(QString::number(b.year)));
            model->setItem(row, 4, new QStandardItem(b.isbn));
            model->setItem(row, 5, new QStandardItem(QString::number(b.total)));
            model->setItem(row, 6, new QStandardItem(QString::number(b.available)));
            ++row;
        }
        return;
    }

    if (currentMode == Mode::Readers) {
        model->clear();
        model->setColumnCount(4);
        model->setHorizontalHeaderLabels({"ID", "ФИО", "Контакт", "Статус"});

        int row = 0;
        for (const auto &r : store.readers) {
            const QString statusText = LibraryStore::readerStatusText(r.blocked);

            bool ok = false;
            if (field == 0) ok = containsCI(r.fullName, query);
            else if (field == 1) ok = containsCI(r.contact, query);
            else ok = containsCI(statusText, query);

            if (!ok) continue;

            model->insertRow(row);
            model->setItem(row, 0, new QStandardItem(QString::number(r.id)));
            model->setItem(row, 1, new QStandardItem(r.fullName));
            model->setItem(row, 2, new QStandardItem(r.contact));
            model->setItem(row, 3, new QStandardItem(statusText));
            ++row;
        }
        return;
    }

    // Loans
    const bool onlyActive = (currentMode == Mode::LoansActive);

    model->clear();
    model->setColumnCount(7);
    model->setHorizontalHeaderLabels({"ID", "Книга", "Читатель", "Выдано", "Срок", "Возврат", "Статус"});

    int row = 0;
    for (const auto &l : store.loans) {
        const bool active = !l.returnDate.isValid();
        if (onlyActive && !active) continue;

        const Book* b = nullptr;
        const Reader* r = nullptr;
        for (const auto &bb : store.books) if (bb.id == l.bookId) { b = &bb; break; }
        for (const auto &rr : store.readers) if (rr.id == l.readerId) { r = &rr; break; }

        const QString bookText = b ? b->title : QString("BookId=%1").arg(l.bookId);
        const QString readerText = r ? r->fullName : QString("ReaderId=%1").arg(l.readerId);
        const QString statusText = LibraryStore::loanStatusText(l);

        bool ok = false;
        if (field == 0) ok = containsCI(bookText, query);
        else if (field == 1) ok = containsCI(readerText, query);
        else ok = containsCI(statusText, query);

        if (!ok) continue;

        model->insertRow(row);
        model->setItem(row, 0, new QStandardItem(QString::number(l.id)));
        model->setItem(row, 1, new QStandardItem(bookText));
        model->setItem(row, 2, new QStandardItem(readerText));
        model->setItem(row, 3, new QStandardItem(l.issueDate.toString("yyyy-MM-dd")));
        model->setItem(row, 4, new QStandardItem(l.dueDate.toString("yyyy-MM-dd")));
        model->setItem(row, 5, new QStandardItem(l.returnDate.isValid() ? l.returnDate.toString("yyyy-MM-dd") : "-"));
        model->setItem(row, 6, new QStandardItem(statusText));
        ++row;
    }
}

void MainWindow::resetSearch()
{
    ui->lineEditSearch->clear();
    refreshForCurrentMode();
}

// ===== Слоты меню =====

void MainWindow::on_actionBooksList_triggered()
{
    setMode(Mode::Books);
}

void MainWindow::on_actionBookAdd_triggered()
{
    if (currentMode != Mode::Books) setMode(Mode::Books);
    addItemForCurrentMode();
}

void MainWindow::on_actionReadersList_triggered()
{
    setMode(Mode::Readers);
}

void MainWindow::on_actionReaderAdd_triggered()
{
    if (currentMode != Mode::Readers) setMode(Mode::Readers);
    addItemForCurrentMode();
}

void MainWindow::on_actionLoanIssue_triggered()
{
    if (store.books.isEmpty() || store.readers.isEmpty()) {
        QMessageBox::warning(this, "Выдать книгу", "Нужны хотя бы 1 книга и 1 читатель.");
        return;
    }

    // Выбор книги (только доступные), строка уникальная за счёт ID
    QStringList bookItems;
    for (const auto &b : store.books) {
        if (b.available > 0) {
            bookItems << QString("[%1] %2 (доступно: %3)").arg(b.id).arg(b.title).arg(b.available);
        }
    }
    if (bookItems.isEmpty()) {
        QMessageBox::warning(this, "Выдать книгу", "Нет доступных экземпляров для выдачи.");
        return;
    }

    bool ok = false;
    const QString bookChoice = QInputDialog::getItem(this, "Выдать книгу", "Книга:", bookItems, 0, false, &ok);
    if (!ok) return;

    const int bookId = extractIdFromBracketPrefix(bookChoice);
    if (bookId <= 0) {
        QMessageBox::warning(this, "Ошибка", "Не удалось определить ID выбранной книги.");
        return;
    }

    // Выбор читателя (только активные), строка уникальная за счёт ID
    QStringList readerItems;
    for (const auto &r : store.readers) {
        if (!r.blocked) {
            readerItems << QString("[%1] %2").arg(r.id).arg(r.fullName);
        }
    }
    if (readerItems.isEmpty()) {
        QMessageBox::warning(this, "Выдать книгу", "Нет активных читателей (все заблокированы).");
        return;
    }

    const QString readerChoice = QInputDialog::getItem(this, "Выдать книгу", "Читатель:", readerItems, 0, false, &ok);
    if (!ok) return;

    const int readerId = extractIdFromBracketPrefix(readerChoice);
    if (readerId <= 0) {
        QMessageBox::warning(this, "Ошибка", "Не удалось определить ID выбранного читателя.");
        return;
    }

    const int days = QInputDialog::getInt(this, "Выдать книгу", "Срок возврата (дней):", 14, 1, 365, 1, &ok);
    if (!ok) return;

    if (!store.issueLoan(bookId, readerId, days)) {
        QMessageBox::warning(this, "Ошибка", "Невозможно выдать книгу (нет экземпляров или читатель заблокирован).");
        return;
    }

    setMode(Mode::LoansActive);
}

void MainWindow::on_actionLoansActive_triggered()
{
    setMode(Mode::LoansActive);
}

void MainWindow::on_actionLoansAll_triggered()
{
    setMode(Mode::LoansAll);
}

// ===== Кнопки нижней панели =====

void MainWindow::on_pushButtonAdd_clicked()
{
    addItemForCurrentMode();
}

void MainWindow::on_pushButtonEdit_clicked()
{
    editItemForCurrentMode();
}

void MainWindow::on_pushButtonDelete_clicked()
{
    deleteItemForCurrentMode();
}

void MainWindow::on_pushButtonRefresh_clicked()
{
    refreshForCurrentMode();
}

// ===== Поиск =====

void MainWindow::on_pushButtonSearch_clicked()
{
    // Если поле пустое — просто вернём полный список текущего режима
    if (ui->lineEditSearch->text().trimmed().isEmpty()) {
        refreshForCurrentMode();
        return;
    }
    applySearch();
}

void MainWindow::on_pushButtonReset_clicked()
{
    resetSearch();
}
