#include "test_support.h"
#include "../bll/PasswordHasher.h"

void test_password_hasher() {
    auto hash=PasswordHasher::hashPassword("sample");
    CHECK(PasswordHasher::validFormat(hash) && PasswordHasher::verifyPassword("sample",hash));
    CHECK(!PasswordHasher::verifyPassword("wrong",hash) && !PasswordHasher::validFormat("bad"));
    CHECK(PasswordHasher::hashPassword("").empty() && PasswordHasher::hashPassword("sample")!=hash);
}
