// RecordFile.h : one class for any binary file of fixed-size records.
// T is the record type (Product, User, Sale...). It must not contain string or vector.
#ifndef RECORDFILE_H
#define RECORDFILE_H

#include <fstream>
#include <string>
#include <vector>
using namespace std;

template <class T>
class RecordFile
{
private:
    string fileName;

public:
    RecordFile(const string& name) { fileName = name; }

    // Number of records = file size / record size
    int count() const
    {
        ifstream in(fileName, ios::binary);
        if (!in)
            return 0;               // no file yet
        in.seekg(0, ios::end);
        return (int)in.tellg() / (int)sizeof(T);
    }

    // Jumps to one record and reads it.
    bool readAt(int position, T& record) const
    {
        ifstream in(fileName, ios::binary);
        in.seekg(position * (int)sizeof(T), ios::beg);
        in.read((char*)&record, sizeof(T));
        return in.good();
    }

    // Jumps to one record and overwrites it. position == count() adds a new record.
    bool writeAt(int position, const T& record)
    {
        if (position < 0 || position > count())
            return false;
        ofstream create(fileName, ios::binary | ios::app);      // creates the file if it is missing
        create.close();
        fstream file(fileName, ios::in | ios::out | ios::binary);
        file.seekp(position * (int)sizeof(T), ios::beg);
        file.write((const char*)&record, sizeof(T));
        file.close();
        return file.good();
    }

    bool append(const T& record) { return writeAt(count(), record); }

    // The index in the vector is the same as the position in the file.
    vector<T> readAll() const
    {
        vector<T> list;
        T record;
        ifstream in(fileName, ios::binary);
        while (in.read((char*)&record, sizeof(T)))
            list.push_back(record);
        return list;
    }
};

#endif
