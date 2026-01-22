#ifndef READER_H
#define READER_H

#include <QString>

struct Reader {
    int id = 0;
    QString fullName;
    QString contact;
    bool blocked = false;
};

#endif

