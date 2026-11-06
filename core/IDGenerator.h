
#ifndef IDGENERATOR_H
#define IDGENERATOR_H

#include <string>
using namespace std;

class IDGenerator {
public:
    static string generate(const string& prefix, int number);
};

#endif
