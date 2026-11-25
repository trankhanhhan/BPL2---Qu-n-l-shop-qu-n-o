#ifndef IMPORTDETAIL_H
#define IMPORTDETAIL_H

#include<string>
using namespace std;

class ImportDetail {
    private:
        string importDetailID;
        string variantID;
        int quantity;
        long long importPrice;
    public:
        ImportDetail();
        ImportDetail(const string& id,
                    const string& variantID,
                    int quantity,
                    long long importPrice);
        //Getter
        string getID() const;
        string getVariantID() const;
        int getQuantity() const;
        long long getImportPrice() const;
        //Setter
        bool setQuantity(int quantity);
        bool setImportPrice(long long price);
        //Calculate
        long long calculateTotal() const;
};

#endif