#include "process/process_executor.hh"

#include <boost/asio.hpp>
#include <boost/asio/awaitable.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/asio/completion_condition.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/error.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/readable_pipe.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/this_coro.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/asio/use_future.hpp>
#include <boost/process/v2/detail/config.hpp>
#include <boost/process/v2/process.hpp>
#include <boost/process/v2/stdio.hpp>
#include <boost/system/detail/error_code.hpp>
#include <boost/system/detail/generic_category.hpp>
#include <cassert>
#include <chrono>
#include <coroutine>
#include <cstdlib>
#include <ctime>
#include <exception>
#include <expected>
#include <filesystem>
#include <future>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace utility {

namespace {
class Task {
 public:
  class promise_type {
   public:
    boost::system::error_code result;

    auto get_return_object() -> Task {
      return Task{std::coroutine_handle<promise_type>::from_promise(*this)};
    }

    static auto initial_suspend() -> std::suspend_never { return {}; }

    static auto final_suspend() noexcept -> std::suspend_always { return {}; }

    void return_value(boost::system::error_code value) { result = value; }

    static void unhandled_exception() { std::terminate(); }
  };

  explicit Task(std::coroutine_handle<promise_type> handle) : handle_(handle) {}

  ~Task() {
    if (handle_) {
      handle_.destroy();
    }
  }

  [[nodiscard]] auto get_result() const -> boost::system::error_code {
    return handle_.promise().result;
  }

 private:
  std::coroutine_handle<promise_type> handle_;
};
}  // namespace

auto ReadPipe(boost::asio::readable_pipe& rx_pipe, std::string& output) -> Task {
  boost::system::error_code rx_pipe_error_code;
  boost::asio::read(rx_pipe, boost::asio::dynamic_buffer(output), rx_pipe_error_code);
  co_return rx_pipe_error_code;
}

auto ProcessExecutor::Execute(const std::filesystem::path& command,
                              const std::vector<std::string>& args,
                              std::chrono::milliseconds timeout) const
    -> std::expected<std::string, Error> {
  (void)timeout;
  boost::asio::io_context ioc;
  boost::asio::readable_pipe rx_pipe{ioc};
  std::string output;

  try {
    boost::process::process process(
        ioc,
        command.string(),
        args,
        boost::process::process_stdio{.in = {}, .out = rx_pipe, .err = rx_pipe});

    auto read_pipe_future = ReadPipe(rx_pipe, output);

    // auto future_status = read_pipe_future.wait_for(timeout);

    // if (std::future_status::timeout == future_status) {
    //   process.terminate();
    //   throw boost::process::system_error(std::make_error_code(std::errc::timed_out), output);
    // }

    const int process_exit_code{process.wait()};
    const auto rx_pipe_error_code = read_pipe_future.get_result();

    if (EXIT_SUCCESS != process_exit_code) {
      return std::unexpected<Error>({.code = {process_exit_code, boost::system::generic_category()},
                                     .message = std::move(output)});
    }
    if (rx_pipe_error_code != boost::asio::error::eof) {
      throw boost::process::system_error(rx_pipe_error_code, output);
    }
  } catch (const boost::process::system_error& exception) {
    return std::unexpected<Error>({.code = exception.code(), .message = std::move(output)});
  } catch (const std::exception& exception) {
    return std::unexpected<Error>(
        {.code = std::make_error_code(std::errc::io_error), .message = exception.what()});
  }

  return output;
}
}  // namespace utility
