#ifndef BOOK_H
#define BOOK_H

#include <QString>

struct Book {
    int id = 0;
    QString title;
    QString author;
    int year = 0;
    QString isbn;
    int total = 0;
    int available = 0;
};

#endif
