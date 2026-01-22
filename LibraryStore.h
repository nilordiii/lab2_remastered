#ifndef LIBRARYSTORE_H
#define LIBRARYSTORE_H

#include <QList>
#include "Book.h"
#include "Reader.h"
#include "Loan.h"

class LibraryStore
{
public:
    LibraryStore();

    // ===== Книги =====
    Book* findBookById(int id);
    bool hasActiveLoansForBook(int bookId) const;
    void addBook(const Book& book);
    bool removeBook(int id);

    // ===== Читатели =====
    Reader* findReaderById(int id);
    bool hasActiveLoansForReader(int readerId) const;
    void addReader(const Reader& reader);
    bool removeReader(int id);

    // ===== Выдачи =====
    Loan* findLoanById(int id);
    bool issueLoan(int bookId, int readerId, int days);
    bool returnLoan(int loanId);
    bool removeLoan(int loanId);

    // ===== Утилиты =====
    static QString readerStatusText(bool blocked);
    static QString loanStatusText(const Loan& loan);

    // ===== Данные =====
    QList<Book> books;
    QList<Reader> readers;
    QList<Loan> loans;

private:
    int nextBookId = 1;
    int nextReaderId = 1;
    int nextLoanId = 1;
};

#endif

