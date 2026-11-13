
#include "IDGenerator.h"
#include <sstream>
#include <iomanip>

string IDGenerator::generate(const string& prefix, int number) {
    if (number <= 0) {
        return "";
    }

    stringstream ss;
    ss << prefix << setw(3) << setfill('0') << number;

    return ss.str();
}
