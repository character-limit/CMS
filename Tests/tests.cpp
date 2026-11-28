
#include <functional>
#include <iostream>
#include <string>

#include "Status.h"

namespace
{
    int passed = 0;
    int failed = 0;

    //test harness
    void runTest(const std::string& id, const std::function<bool()>& test)
    {
        bool pass = false;
        std::string failureException = "  (No Failure Exception Outputted)";
        try
        {
            pass = test();
        }
        catch (const std::exception& error)
        {
            failureException = std::string("  (Exception: ") + error.what() + ")";
        }
        if (pass) { ++passed; } else { ++failed; }
        std::cout << "TEST: " << id << " - " << (pass? "PASS " : ("FAIL \n" + failureException)) << '\n';
    }
}



int main()
{
    std::cout << "=== Automated Tests ===\n\n";

    std::cout << '\n' << passed << " Passed, " << failed << " Failed\n";
    return failed == 0 ? 0 : 1;
}