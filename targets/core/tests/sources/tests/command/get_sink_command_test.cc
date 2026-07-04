#include "pas-core/command/get_sink_command.hh"

#include <gtest/gtest.h>

#include <expected>
#include <string>
#include <system_error>

#include "pas-core/command/command_executor.hh"

namespace {
class GetSinkCommandTest : public ::testing::Test {};
}  // namespace

TEST_F(GetSinkCommandTest, CommandRun) {
  pas::command::GetSinkCommand command;
  pas::command::CommandExecutor executor;

  std::expected<std::string, std::error_code> result;
  ASSERT_NO_THROW(result = executor.Execute(command));

  ASSERT_TRUE(result.has_value());
  ASSERT_FALSE(result.value().empty());
};
