#ifndef PAS_COMMAND_COMMANDEXECUTOR_HH
#define PAS_COMMAND_COMMANDEXECUTOR_HH

#include <concepts>
#include <expected>
#include <string>
#include <system_error>
#include <variant>

#include "get_sink_command.hh"

namespace pas::command {
template <typename T>
concept ExecutableCommand = requires(const T& cmd) {
  { cmd() } -> std::convertible_to<std::expected<std::string, std::error_code>>;
};

class CommandExecutor {
 public:
  using Command = std::variant<GetSinkCommand>;

  auto Execute(const Command& command) -> std::expected<std::string, std::error_code>;

 private:
  template <ExecutableCommand T>
  auto ExecuteCommand(const T& command) -> std::expected<std::string, std::error_code> {
    return command();
  }
};

}  // namespace pas::command

#endif
