#include <iostream>
#include <vector>
#include <string>
#include <cstring>

#include <common/logger.h>
#include <common/c++/stream.h>
#include <common/c++/linereader.h>

void CreateMemoryStream(common::Stream **stream, const void* data, size_t size, error* err)
{
    common::MemoryStreamBuffer *mem = nullptr;
    common::Pointer<common::PStream> pstream;

    CreateMemoryStreamBufferConst(data, size, mem, err);
    ERROR_CHECK(err);

    CreateMemoryStream(mem, common::NoSynchronization, pstream.GetAddressOf(), err);
    ERROR_CHECK(err);

    pstream->ToStream(stream, err);
    ERROR_CHECK(err);
exit:
    if (mem)
       delete mem;
}

struct TestCase
{
    std::string name;
    std::string input;
    bool preserveNewline;
    std::vector<std::string> expectedLines;
    std::vector<size_t> expectedLengths;
    size_t skipAmount = 0;
    bool expectError = false;
};

bool Verify(const std::string& name, const std::string& exp, char* act, const std::string& type)
{
    bool pass = true;
    if (exp == "NULL")
    {
        if (act != nullptr)
        {
            std::cerr << "[FAILED] " << name << " (" << type << ") -> Expected: NULL, Got: " 
                      << (act ? act : "nullptr") << std::endl;
            pass = false;
        }
    }
    else if (act == nullptr || std::string(act) != exp)
    {
        std::cerr << "[FAILED] " << name << " (" << type << ") -> Expected: " 
                  << exp << ", Got: " << (act ? act : "NULL") << std::endl;
        pass = false;
    }

    if (pass)
    {
        std::cout << "[PASSED] " << name << " (" << type << ")" << std::endl;
    }
    return pass;
}

int main()
{
    std::vector<TestCase> tests =
    {
        {"Basic_NL_False", "Line1\nLine2\n", false, {"Line1", "Line2"}, {6, 6}},
        {"Basic_NL_True", "Line1\nLine2\n", true, {"Line1\n", "Line2\n"}, {6, 6}},
        {"CRLF_False", "Line1\r\nLine2\r\n", false, {"Line1", "Line2"}, {7, 7}},
        {"CRLF_True", "Line1\r\nLine2\r\n", true, {"Line1\r\n", "Line2\r\n"}, {7, 7}},
        {"CR_False", "Line1\rLine2\r", false, {"Line1", "Line2"}, {6, 6}},
        {"CR_True", "Line1\rLine2\r", true, {"Line1\r", "Line2\r"}, {6, 6}},
        {"NoNewline", "SingleLine", false, {"SingleLine", "NULL"}, {10, 0}},
        {"EmptyStream", "", false, {"NULL"}, {0}},
        {"Skip_Middle", "SkipMe\nKeepMe", false, {"KeepMe"}, {6}, 7},
        {"Skip_Exact", "A\nB\nC\n", false, {"B", "C"}, {2, 2}, 2},
        {"Skip_PastEOF", "Short", false, {}, {}, 100, true}
    };

    int totalPassed = 0;
    int totalFailed = 0;

    log_register_callback(
        [] (void *ctx, const char *msg)
        {
            std::cerr << msg << std::endl;
        },
        nullptr
    );

    for (const auto& test : tests)
    {
        std::cout << "\n--- Running: " << test.name << " ---" << std::endl;
        
        error err;
        bool testPassed = false;

        common::Pointer<common::Stream> stream;

        CreateMemoryStream(stream.GetAddressOf(), test.input.c_str(), test.input.length(), &err);
        common::LineReader reader(stream.Get());
        ERROR_CHECK(&err);

        reader.PreserveNewline = test.preserveNewline;

        if (test.expectError)
        {
            int rc = reader.Skip(test.skipAmount, &err);
            if (rc < test.skipAmount && !reader.ReadLine(&err) && !ERROR_FAILED(&err))
            {
                std::cout << "[PASSED] (Expected Error Caught)" << std::endl;
                testPassed = true;
            }
            else
            {
                std::cerr << "[FAILED] (Expected error but none was thrown)" << std::endl;
            }
        }
        else
        {
            reader.Skip(test.skipAmount, &err);
            ERROR_CHECK(&err);

            bool pass = true;
            for (size_t i = 0; i < test.expectedLines.size(); ++i)
            {
                char* result = reader.ReadLine(&err);
                ERROR_CHECK(&err);

                if (!Verify(test.name, test.expectedLines[i], result, "ReadLine"))
                {
                    pass = false;
                }

                if (reader.GetLastLineLength() != test.expectedLengths[i])
                {
                    std::cerr << "[FAILED] " << test.name << " (Length) -> Expected: " 
                              << test.expectedLengths[i] << ", Got: " << reader.GetLastLineLength() << std::endl;
                    pass = false;
                }
            }
            testPassed = pass;
        }

    exit:
        if (ERROR_FAILED(&err))
        {
            std::cerr << "[FAILED] " << test.name << " due to error" << std::endl;
        }
        if (testPassed) totalPassed++;
        else totalFailed++;
    }

    std::cout << "\n================================" << std::endl;
    std::cout << "TEST SUMMARY" << std::endl;
    std::cout << "Passed: " << totalPassed << std::endl;
    std::cout << "Failed: " << totalFailed << std::endl;
    std::cout << "================================" << std::endl;

    return totalFailed ? 1 : 0;
}
