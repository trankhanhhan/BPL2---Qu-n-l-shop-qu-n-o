#pragma once

enum class Role { Admin, Employee };

enum class Permission {
    ReadCatalog, ManageCatalog, ViewImportPrice,
    ReadCustomers, EditCustomers, ManageCustomers,
    ReadInvoices, ManageInvoices, ViewAllInvoices, CancelCompletedInvoice,
    ManageImports, ManageEmployees, ReadHistory, ReadReports, ChangePassword
};

inline bool roleHasPermission(Role role, Permission permission) {
    switch (permission) {
    case Permission::ReadCatalog:
    case Permission::ReadCustomers:
    case Permission::EditCustomers:
    case Permission::ReadInvoices:
    case Permission::ManageInvoices:
    case Permission::ChangePassword:
        return true;
    case Permission::ManageCatalog:
    case Permission::ViewImportPrice:
    case Permission::ManageCustomers:
    case Permission::ViewAllInvoices:
    case Permission::CancelCompletedInvoice:
    case Permission::ManageImports:
    case Permission::ManageEmployees:
    case Permission::ReadHistory:
    case Permission::ReadReports:
        return role == Role::Admin;
    }
    return false;
}
