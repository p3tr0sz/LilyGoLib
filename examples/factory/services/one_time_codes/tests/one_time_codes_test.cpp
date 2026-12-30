#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  one_time_codes_test.cpp
 * @brief Host tests with the examples of RFC 6238, appendix B.
 */
#include "services/one_time_codes/one_time_codes.h"

#include "tools/host_test.h"

namespace {

const char *const SECRET = "GEZDGNBVGY3TQOJQGEZDGNBVGY3TQOJQ";      /* 12345678901234567890 */

std::string code_at(long long epoch)
{
    char code[9] = "";
    EXPECT_TRUE(totp_code(SECRET, epoch, 8, 30, code));
    return code;
}

}   // namespace

TEST(one_time_codes_are_those_of_the_rfc)
{
    EXPECT_TRUE(code_at(59) == "94287082");
    EXPECT_TRUE(code_at(1111111109) == "07081804");
    EXPECT_TRUE(code_at(1234567890) == "89005924");
    EXPECT_TRUE(code_at(20000000000) == "65353130");
}

TEST(one_time_codes_refuse_what_is_no_secret)
{
    std::string bytes;
    char code[9];
    EXPECT_TRUE(base32_decode("gezd gnbv-gy3t qojq\n", bytes) && bytes == "1234567890");
    EXPECT_FALSE(base32_decode("GEZ1", bytes));
    EXPECT_FALSE(base32_decode("", bytes));
    EXPECT_FALSE(totp_code(SECRET, 59, 5, 30, code));
    EXPECT_FALSE(totp_code(SECRET, 59, 6, 0, code));
}

#endif
