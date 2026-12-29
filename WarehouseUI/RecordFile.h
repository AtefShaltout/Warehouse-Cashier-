// RecordFile.h : one class that handles any binary file of fixed-size records.
// T is the record type (Product, User or Sale).
// T must not contain string or vector, because we write its bytes as they are.
// The code is in the .h file because the compiler needs it to build each version of T.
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
    RecordFile(const string& name)
    {
        fileName = name;
    }

    // Number of records = file size / record size
    int count() const
    {
        ifstream in(fileName, ios::in | ios::binary);
        if (!in)
        {
            return 0;               // no file yet
        }
        in.seekg(0, ios::end);
        long long bytes = in.tellg();
        return (int)(bytes / (long long)sizeof(T));
    }

    // Jumps to one record and reads it.
    bool readAt(int position, T& record) const
    {
        if (position < 0 || position >= count())
        {
            return false;
        }
        ifstream in(fileName, ios::in | ios::binary);
        in.seekg((streamoff)position * (streamoff)sizeof(T), ios::beg);
        in.read((char*)&record, sizeof(T));
        return in.good();
    }

    // Jumps to one record and overwrites it. position == count() adds a new record.
    bool writeAt(int position, const T& record)
    {
        if (position < 0 || position > count())
        {
            return false;
        }

        // ios::in | ios::out needs a file that exists, so create it if it is missing.
        // ios::app never erases what is already in the file.
        ofstream create(fileName, ios::out | ios::binary | ios::app);
        create.close();

        fstream file(fileName, ios::in | ios::out | ios::binary);
        if (!file)
        {
            return false;
        }
        file.seekp((streamoff)position * (streamoff)sizeof(T), ios::beg);
        file.write((const char*)&record, sizeof(T));
        file.flush();
        return file.good();
    }

    bool append(const T& record)
    {
        return writeAt(count(), record);
    }

    // The index in the vector is the same as the position in the file.
    vector<T> readAll() const
    {
        vector<T> list;
        T record;
        ifstream in(fileName, ios::in | ios::binary);
        while (in.read((char*)&record, sizeof(T)))
        {
            list.push_back(record);
        }
        return list;
    }

    int countDamaged() const
    {
        vector<T> list = readAll();
        int damaged = 0;
        for (int i = 0; i < (int)list.size(); i++)
        {
            if (!isValid(list[i]))
            {
                damaged++;
            }
        }
        return damaged;
    }
};

#endif
