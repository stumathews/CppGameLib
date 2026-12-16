
#include <gtest/gtest.h>
#include <net/http/HttpClient.h>

using namespace std;
namespace gamelib
{
    class HttpTests: public testing::Test
    {
    protected:


        void SetUp() override
        {
        }

        void TearDown() override
        {
        }

    };

    TEST_F(HttpTests, Get)
    {
        gamelib::HttpClient client;
        auto response = client.Get("http://www.google.com/");
        std::cout << response << std::endl;
        EXPECT_NE("", response);
    }


}
