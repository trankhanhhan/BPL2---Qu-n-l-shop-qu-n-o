#include "../bll/ShopManager.h"
#include <iostream>

// PowerShell doc mat khau an va truyen cac truong qua stdin.
int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "Cach dung: setup_admin <thu_muc_data> status|setup|login\n";
        return 1;
    }
    ShopManager shop(argv[1]);
    if (!shop.initialize()) {
        std::cerr << shop.lastError() << '\n';
        return 1;
    }
    std::string mode = argv[2], name, phone, username, password, confirmation;
    if (mode == "status") {
        std::cout << (shop.needsAdminSetup() ? "SETUP" : "LOGIN") << '\n';
        return 0;
    }
    if (mode == "setup") {
        if (!std::getline(std::cin,name) || !std::getline(std::cin,phone) ||
            !std::getline(std::cin,username) || !std::getline(std::cin,password) ||
            !std::getline(std::cin,confirmation)) return 1;
        if (shop.setupAdmin(name, phone, username, password, confirmation)) {
            std::cout << "Da luu Admin. Moi dang nhap.\n";
            return 0;
        }
    } else if (mode == "login") {
        if (!std::getline(std::cin,username) || !std::getline(std::cin,password)) return 1;
        if (shop.login(username, password)) {
            std::cout << shop.getCurrentEmployeeID() << " | "
                      << (shop.isAdmin() ? "ADMIN" : "EMPLOYEE") << '\n';
            return 0;
        }
    } else return 1;
    std::cerr << shop.lastError() << '\n';
    return 1;
}
