#include "pas-core/command/get_sink_command.hh"

#include <expected>
#include <string>
#include <system_error>

namespace pas::command {
auto GetSinkCommand::operator()() const -> std::expected<std::string, std::error_code> {
  return {};
};
}  // namespace pas::command
