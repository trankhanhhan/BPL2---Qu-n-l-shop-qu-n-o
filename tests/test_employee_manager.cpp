#include "test_support.h"
#include "../bll/PeopleManager.h"

void test_employee_manager() {
    FileHandler::Data data;
    EmployeeManager manager(data);
    string id;
    CHECK(!manager.add("An","0901111111","OTHER",id));
    CHECK(manager.add("An","0901111111","ADMIN",id));
    CHECK(!manager.setActive(id,false) && !manager.update(id,"An","0901111111","EMPLOYEE"));
    CHECK(!manager.setAttendance(id,-1) && manager.setAttendance(id,2));
    CHECK(manager.findByID(id)->getAttendance()==2);
}
