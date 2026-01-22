#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStandardItemModel>

#include "LibraryStore.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // ===== Меню: Книги =====
    void on_actionBooksList_triggered();
    void on_actionBookAdd_triggered();

    // ===== Меню: Читатели =====
    void on_actionReadersList_triggered();
    void on_actionReaderAdd_triggered();

    // ===== Меню: Выдачи =====
    void on_actionLoanIssue_triggered();
    void on_actionLoansActive_triggered();
    void on_actionLoansAll_triggered();

    // ===== Кнопки нижней панели =====
    void on_pushButtonAdd_clicked();
    void on_pushButtonEdit_clicked();
    void on_pushButtonDelete_clicked();
    void on_pushButtonRefresh_clicked();

    // ===== Поиск =====
    void on_pushButtonSearch_clicked();
    void on_pushButtonReset_clicked();

private:
    enum class Mode {
        Books,
        Readers,
        LoansActive,
        LoansAll
    };

    Ui::MainWindow *ui;
    QStandardItemModel *model;
    Mode currentMode{Mode::Books};

    // Хранилище данных (вместо глобальных списков)
    LibraryStore store;

    // ===== UI setup =====
    void setupCommonTableView();
    void setMode(Mode mode);
    void updateUiForMode();

    // ===== Отрисовка таблиц =====
    void showBooks();
    void showReaders();
    void showLoans(bool onlyActive);

    // ===== Выбор строки =====
    int selectedRow() const;
    int idFromRow(int row) const;

    // ===== CRUD по режиму =====
    void addItemForCurrentMode();
    void editItemForCurrentMode();
    void deleteItemForCurrentMode();
    void refreshForCurrentMode();

    // ===== Поиск =====
    void applySearch();
    void resetSearch();
};

#endif // MAINWINDOW_H



