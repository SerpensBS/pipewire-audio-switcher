#include "pas-core/command/command_executor.hh"

#include <expected>
#include <string>
#include <system_error>
#include <variant>

namespace pas::command {

auto CommandExecutor::Execute(const Command& command)
    -> std::expected<std::string, std::error_code> {
  return std::visit(
      [this](const ExecutableCommand auto& command) -> auto { return ExecuteCommand(command); },
      command);
}

}  // namespace pas::command
