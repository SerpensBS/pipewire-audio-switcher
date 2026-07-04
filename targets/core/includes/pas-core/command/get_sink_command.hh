#ifndef PAS_COMMAND_GETSINKCOMMAND_HH
#define PAS_COMMAND_GETSINKCOMMAND_HH

#include <expected>
#include <string>
#include <system_error>

namespace pas::command {
class GetSinkCommand {
 public:
  auto operator()() const -> std::expected<std::string, std::error_code>;
};
}  // namespace pas::command

#endif
