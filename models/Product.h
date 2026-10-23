#ifndef PRODUCT_H
#define PRODUCT_H

#include<string>
using namespace std;

class Product {
    private:
        string productID;
        string productName;
        string categoryID;
        string brand;
        string material;

        double importPrice;
        double salePrice;
        bool status;
    public:
        Product();
        Product(const string& id,
                const string& name,
                const string& categoryID,
                const string& brand,
                const string& material,
                double importPrice,
                double salePrice);
        //Getter
        string getID() const;
        string getName() const;
        string getCategoryID() const;
        string getBrand() const;
        string getMaterial() const;
        double getImportPrice() const;
        double getSalePrice() const;
        bool getStatus() const;
        //Setter
        void setName(const string& name);
        void setCategoryID(const string& ID);
        void setBrand(const string& brand);
        void setMaterial(const string& material);
        bool setImportPrice(double price);
        bool setSalePrice(double price);
        //Delete & Restore
        void softDelete();
        void restore();
};

#endif