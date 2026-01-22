#include "LibraryStore.h"
#include <algorithm>

LibraryStore::LibraryStore() = default;

// ===== Книги =====
Book* LibraryStore::findBookById(int id)
{
    for (auto &b : books)
        if (b.id == id)
            return &b;
    return nullptr;
}

bool LibraryStore::hasActiveLoansForBook(int bookId) const
{
    for (const auto &l : loans)
        if (l.bookId == bookId && !l.returnDate.isValid())
            return true;
    return false;
}

void LibraryStore::addBook(const Book& book)
{
    Book b = book;
    b.id = nextBookId++;
    b.available = b.total;
    books.push_back(b);
}

bool LibraryStore::removeBook(int id)
{
    if (hasActiveLoansForBook(id))
        return false;

    books.erase(std::remove_if(books.begin(), books.end(),
                               [id](const Book& b){ return b.id == id; }),
                books.end());

    loans.erase(std::remove_if(loans.begin(), loans.end(),
                               [id](const Loan& l){ return l.bookId == id; }),
                loans.end());
    return true;
}

// ===== Читатели =====
Reader* LibraryStore::findReaderById(int id)
{
    for (auto &r : readers)
        if (r.id == id)
            return &r;
    return nullptr;
}

bool LibraryStore::hasActiveLoansForReader(int readerId) const
{
    for (const auto &l : loans)
        if (l.readerId == readerId && !l.returnDate.isValid())
            return true;
    return false;
}

void LibraryStore::addReader(const Reader& reader)
{
    Reader r = reader;
    r.id = nextReaderId++;
    readers.push_back(r);
}

bool LibraryStore::removeReader(int id)
{
    if (hasActiveLoansForReader(id))
        return false;

    readers.erase(std::remove_if(readers.begin(), readers.end(),
                                 [id](const Reader& r){ return r.id == id; }),
                  readers.end());

    loans.erase(std::remove_if(loans.begin(), loans.end(),
                               [id](const Loan& l){ return l.readerId == id; }),
                loans.end());
    return true;
}

// ===== Выдачи =====
Loan* LibraryStore::findLoanById(int id)
{
    for (auto &l : loans)
        if (l.id == id)
            return &l;
    return nullptr;
}

bool LibraryStore::issueLoan(int bookId, int readerId, int days)
{
    Book* book = findBookById(bookId);
    Reader* reader = findReaderById(readerId);

    if (!book || !reader || reader->blocked || book->available <= 0)
        return false;

    Loan loan;
    loan.id = nextLoanId++;
    loan.bookId = bookId;
    loan.readerId = readerId;
    loan.issueDate = QDate::currentDate();
    loan.dueDate = loan.issueDate.addDays(days);

    book->available--;
    loans.push_back(loan);
    return true;
}

bool LibraryStore::returnLoan(int loanId)
{
    Loan* loan = findLoanById(loanId);
    if (!loan || loan->returnDate.isValid())
        return false;

    Book* book = findBookById(loan->bookId);
    if (book)
        book->available++;

    loan->returnDate = QDate::currentDate();
    return true;
}

bool LibraryStore::removeLoan(int loanId)
{
    Loan* loan = findLoanById(loanId);
    if (!loan)
        return false;

    if (!loan->returnDate.isValid()) {
        Book* book = findBookById(loan->bookId);
        if (book)
            book->available++;
    }

    loans.erase(std::remove_if(loans.begin(), loans.end(),
                               [loanId](const Loan& l){ return l.id == loanId; }),
                loans.end());
    return true;
}

// ===== Утилиты =====
QString LibraryStore::readerStatusText(bool blocked)
{
    return blocked ? "Заблокирован" : "Активен";
}

QString LibraryStore::loanStatusText(const Loan& loan)
{
    if (loan.returnDate.isValid())
        return "Возвращено";
    if (loan.dueDate < QDate::currentDate())
        return "Просрочено";
    return "Выдано";
}
