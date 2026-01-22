#ifndef LOAN_H
#define LOAN_H

#include <QDate>

struct Loan {
    int id = 0;
    int bookId = 0;
    int readerId = 0;
    QDate issueDate;
    QDate dueDate;
    QDate returnDate;
};

#endif
