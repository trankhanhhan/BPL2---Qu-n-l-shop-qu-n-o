#ifndef IMPORTDETAIL_H
#define IMPORTDETAIL_H

#include<string>
using namespace std;

class ImportDetail {
    private:
        string importDetailID;
        string variantID;
        int quantity;
        double importPrice;
    public:
        ImportDetail();
        ImportDetail(const string& id,
                    const string& variantID,
                    int quantity,
                    double importPrice);
        //Getter
        string getID() const;
        string getVariantID() const;
        int getQuantity() const;
        double getImportPrice() const;
        //Setter
        bool setQuantity(int quantity);
        bool setImportPrice(double price);
        //Calculate
        double calculateTotal() const;
};

#endif