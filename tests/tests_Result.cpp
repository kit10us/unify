/*
 * Unify Library
 * https://github.com/kit10us/unify
 * Copyright (c) 2002, Kit10 Studios LLC
 *
 * This file is part of Unify Library (a.k.a. Unify)
 *
 * Unify is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Unify is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Unify.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <gtest/gtest.h>

#include <unify/Result.h>
#include <chrono>
#include <iomanip>

class ResultTests : public ::testing::Test
{ 
protected:
    void SetUp() override
    {
        // Code here will be called immediately after the constructor (right before each test).
    }

    void TearDown() override
    {
        // Code here will be called immediately after each test (right before the destructor).
    }  
};

unify::Result<> DefaultSuccess()
{
    return {};
}

unify::Result<> DefaultFailure()
{
    return unify::Failure{};
}

unify::Result<> FailureWithMessage()
{
    return unify::Failure{ "Failure Message." };
}

unify::Result<> FailureFromFailure()
{
    auto failure = FailureWithMessage();
    return failure;
}

enum class TestEnum
{
    Value1,
    Value2,
    Value3
};

unify::Result<TestEnum> ValueSuccess()
{
    return TestEnum::Value1;
}

unify::Result<TestEnum> ValueFailure()
{
    return unify::Failure{ "Value failure." };
}

TEST_F(ResultTests, DefaultSuccess)
{
    auto default_result = DefaultSuccess();
    EXPECT_TRUE(default_result == true);
    unify::Success success{};
    EXPECT_EQ(typeid(*default_result) == typeid(success), true);
}

TEST_F(ResultTests, DefaultFailure)
{
    auto default_result = DefaultFailure();
    EXPECT_TRUE(default_result == false);
    EXPECT_TRUE(default_result.Failure().Message().empty());
}

TEST_F(ResultTests, FailureWithMessage)
{
    auto default_result = FailureWithMessage();
    EXPECT_TRUE(default_result == false);
    EXPECT_TRUE(!default_result);
    EXPECT_STREQ(default_result.Failure().Message().c_str(), "Failure Message.");
}

TEST_F(ResultTests, FailureFromFailure)
{
    auto failure = FailureFromFailure();
    EXPECT_TRUE(failure == false);
    EXPECT_STREQ(failure.Failure().Message().c_str(), "Failure Message.");
}

TEST_F(ResultTests, ValueSuccess)
{
    auto default_result = ValueSuccess();
    EXPECT_TRUE(default_result == true);
    EXPECT_EQ(default_result.Value(), TestEnum::Value1);
}

TEST_F(ResultTests, Dereference)
{
    auto default_result = DefaultFailure();
    EXPECT_TRUE(!default_result);
    EXPECT_TRUE(default_result.Failure().Message().empty());
}

TEST_F(ResultTests, OperatorValueSuccess)
{
    auto value_result = ValueSuccess();
    EXPECT_TRUE(value_result == true);
    EXPECT_EQ(value_result.Value(), TestEnum::Value1);
}

TEST_F(ResultTests, OperatorValueFailure)
{
    auto value_result = ValueFailure();
    EXPECT_TRUE(value_result == false);
    EXPECT_STREQ(value_result.Failure().Message().c_str(), "Value failure.");
}

TEST_F(ResultTests, Or)
{
    EXPECT_EQ(ValueFailure().Or(TestEnum::Value2), TestEnum::Value2);
    EXPECT_EQ(ValueSuccess().Or(TestEnum::Value3), TestEnum::Value1);
}


unify::Result<> ResultSuccessTestEnum()
{
    return unify::Failure{ "Test" };
}

unify::Result<TestEnum, unify::Failure> ResultFailureTestEnum()
{
    return ResultSuccessTestEnum().Failure();
}

TEST_F(ResultTests, ReframeOnSuccessTypes)
{
    auto result = ResultFailureTestEnum();
    EXPECT_TRUE(result == false);
    EXPECT_STREQ(result.Failure().Message().c_str(), "Test");
}



bool TestReturnBool()
{
    static uint32_t counter {};
    counter++;
    return true;
}

uint32_t TestReturnUInt32()
{
    static uint32_t counter {};
    counter++;
    return counter;
}

unify::Result<> TestReturnSuccess()
{
    static uint32_t counter {};
    counter++;
    return {};
}

unify::Result<> TestReturnFailure()
{
    static uint32_t counter {};
    counter++;
    return unify::Failure{};
}

unify::Result<> TestReturnFailureText()
{
    static uint32_t counter {};
    counter++;
    return unify::Failure{"Failure"};
}



/// @brief Counter used to measure how many times a result success is copy constructed.
class Counter
{
public:
    static int count;

    Counter()
    {
        count++;
    }
};

int Counter::count = 0;

unify::Result<Counter> TestResultRecurse(int recurse)
{
    if (recurse == 0)
    {
        return {};
    }

    return std::move(TestResultRecurse(recurse - 1));
}

unify::Result<Counter> ResultWithCounterOne()
{
    Counter::count = 0;
    return Counter{};
}

unify::Result<Counter> ResultWithCounterTwo()
{
    auto result = ResultWithCounterOne();
    return result;
}

unify::Result<Counter> ResultWithCounterThree()
{
    auto result = ResultWithCounterTwo();
    return result;
}

unify::Result<Counter> ResultWithCounterFour()
{
    auto result = ResultWithCounterThree();
    return result;
}


struct SimpleFailure
{
    SimpleFailure() {}
    SimpleFailure(std::string_view) {};
    //SimpleFailure(SimpleFailure&) = delete;
    
    //std::string x;
    char* y;
};

unify::Result<unify::Success, SimpleFailure> ResultSimpleSuccess()
{
    return {};
}

unify::Result<unify::Success, SimpleFailure> ResultSimpleFailure()
{
    return SimpleFailure{};
}

unify::Result<unify::Success, SimpleFailure> ResultSimpleFailureText()
{
    return SimpleFailure{"Failure message"};
}

constexpr size_t FailureTextMaxSize = 100;

TEST_F(ResultTests, CounterTestOnce)
{
    auto result = ResultWithCounterOne();
    EXPECT_EQ(Counter::count, 1);
}

TEST_F(ResultTests, CounterTestFourTimes)
{
    auto result = ResultWithCounterFour();
    EXPECT_EQ(Counter::count, 1);
}


TEST_F(ResultTests, SpeedTest)
{
    using namespace std::chrono_literals;
    
    size_t baseline_iterations {};

    size_t simple_success_iterations {};
    size_t simple_failure_iterations {};
    size_t simple_failure_text_iterations {};

    size_t call_duration_ms = 1000;
    size_t call_iterations = 1;

    size_t bool_iterations {};
    size_t uint32_iterations {};
    size_t success_iterations {};
    size_t failure_iterations {};
    size_t failure_text_iterations {};
    size_t recurse_iterations {};

    auto TestFunc = [&]()
    {
        {
            auto begin = std::chrono::steady_clock::now();
            do
            {
                baseline_iterations++;
            } while ((std::chrono::steady_clock::now() - begin) < std::chrono::milliseconds(call_duration_ms));
        }

        {
            auto begin = std::chrono::steady_clock::now();
            do
            {
                auto result = ResultSimpleSuccess(); 
                simple_success_iterations++;
            } while ((std::chrono::steady_clock::now() - begin) < std::chrono::milliseconds(call_duration_ms));
        }

        {
            auto begin = std::chrono::steady_clock::now();
            do
            {
                auto result = ResultSimpleFailure(); 
                simple_failure_iterations++;
            } while ((std::chrono::steady_clock::now() - begin) < std::chrono::milliseconds(call_duration_ms));
        }

        {
            auto begin = std::chrono::steady_clock::now();
            do
            {
                auto result = ResultSimpleFailureText(); 
                simple_failure_text_iterations++;
            } while ((std::chrono::steady_clock::now() - begin) < std::chrono::milliseconds(call_duration_ms));
        }

        {
            auto begin = std::chrono::steady_clock::now();
            do
            {
                auto result = TestReturnBool();
                bool_iterations++;
            } while ((std::chrono::steady_clock::now() - begin) < std::chrono::milliseconds(call_duration_ms));
        }
    
        {
            auto begin = std::chrono::steady_clock::now();
            do
            {
                auto result = TestReturnUInt32();
                uint32_iterations++;
            } while ((std::chrono::steady_clock::now() - begin) < std::chrono::milliseconds(call_duration_ms));
        }
        
        {
            auto begin = std::chrono::steady_clock::now();
            do
            {
                auto result = TestReturnSuccess(); 
                success_iterations++;
            } while ((std::chrono::steady_clock::now() - begin) < std::chrono::milliseconds(call_duration_ms));
        }

        {
            auto begin = std::chrono::steady_clock::now();
            do
            {
                auto result = TestResultRecurse(10); 
                recurse_iterations++;
            } while ((std::chrono::steady_clock::now() - begin) < std::chrono::milliseconds(call_duration_ms));
        }

        {
            auto begin = std::chrono::steady_clock::now();
            do
            {
                auto result = TestReturnFailure(); 
                failure_iterations++;
            } while ((std::chrono::steady_clock::now() - begin) < std::chrono::milliseconds(call_duration_ms));
        }

        {
            auto begin = std::chrono::steady_clock::now();
            do
            {
                auto result = TestReturnFailureText(); 
                failure_text_iterations++;
            } while ((std::chrono::steady_clock::now() - begin) < std::chrono::milliseconds(call_duration_ms));
        }
    };

    for (size_t i = 0; i < call_iterations; i++)
    {
        TestFunc();
    }

    int left_align_width = 30;
    int right_align_width = 11;

    auto PrintResults = [&](std::string name, int iterations) {
        std::cout << std::left << "\n[ METRIC   ] " << std::setw(left_align_width) << name << std::setw(right_align_width) << std::right << iterations << std::flush;
        ::testing::Test::RecordProperty(name, std::to_string(iterations));
    };

    PrintResults("Call iterations    ", call_iterations);
    PrintResults("Call duration ms   ", call_duration_ms);

    PrintResults("Baseline iterations", baseline_iterations);
    PrintResults("Simple success iterations", simple_success_iterations);
    PrintResults("Simple failure iterations", simple_failure_iterations);

    PrintResults("Simple failure text iterations", simple_failure_text_iterations);
    PrintResults("Bool iterations", bool_iterations);
    PrintResults("UInt32 iterations", uint32_iterations);

    PrintResults("Success iterations ", success_iterations);
    PrintResults("Recurse iterations ", recurse_iterations);
    PrintResults("Failure iterations ", failure_iterations);
    PrintResults("Failure text iterations ", failure_text_iterations);

    std::cout << "\n";
}