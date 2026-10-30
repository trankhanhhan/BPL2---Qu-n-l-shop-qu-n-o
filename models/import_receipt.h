#ifndef IMPORTRECEIPT_H
#define IMPORTRECEIPT_H

#include <string>
#include <vector>
#include "import_detail.h"
using namespace std;

enum class ImportStatus {
    Draft,
    Completed,
    Cancelled
};

class ImportReceipt {
    private:
        string importID;
        string importDate;
        vector<ImportDetail> details;
        ImportStatus status;
    public:
        ImportReceipt();
        ImportReceipt(const string& id,
                    const string& date);
        //Getter
        string getId() const;
        string getDate() const;
        ImportStatus getStatus() const;
        const vector<ImportDetail>& getDetails() const;
        //Setter
        bool addDetail(const ImportDetail& detail);
        bool removeDetail(const string& detailId);
        const ImportDetail* findDetail(
            const string& detailId) const;
        //Calculate
        double calculateTotal() const;
        //Status
        bool complete();
        bool cancel();
};

#endif
