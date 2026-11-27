#include "test_support.h"
#include "../bll/PeopleManager.h"

void test_customer_manager() {
    FileHandler::Data data;
    CustomerManager manager(data);
    string id;
    CHECK(!manager.add("An","abc","Hue",id));
    CHECK(manager.add("An","0901111111","Hue",id) && id=="KH001");
    CHECK(manager.setActive(id,false) && !manager.update(id,"An","0901111111","Hue"));
    CHECK(manager.setActive(id,true) && manager.update(id,"Lan","0901111111","Hue"));
}
