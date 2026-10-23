#ifndef CATEGORY_H
#define CATEGORY_H

#include <string>
using namespace std;

class Category {
private:
    string categoryID;
    string categoryName;
    bool status;

public:
    Category();
    Category(const string& id, const string& name);

    string getID() const;
    string getName() const;
    bool getStatus() const;

    void setName(const string& name);

    void softDelete();
    void restore();
};

#endif