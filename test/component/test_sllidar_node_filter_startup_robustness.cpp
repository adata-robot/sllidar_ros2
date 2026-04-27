#include <gtest/gtest.h>

// This is a dummy C++ test file.
// Its sole purpose is to provide an executable that launch_testing can monitor.
// The actual robustness assertions are made in the Python launch test file.

TEST(NodeStartupRobustnessDummyTest, AlwaysPasses) {
  SUCCEED() << "Dummy C++ test always passes. Actual checks are in Python.";
}