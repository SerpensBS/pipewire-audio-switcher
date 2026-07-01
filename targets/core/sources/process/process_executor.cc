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
#include <cstdlib>
#include <exception>
#include <expected>
#include <filesystem>
#include <future>
#include <string>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

namespace utility {
auto ReadPipe(boost::asio::readable_pipe& rx_pipe, std::string& output)
    -> boost::asio::awaitable<boost::system::error_code> {
  boost::system::error_code rx_pipe_error_code;

  co_await boost::asio::async_read(
      rx_pipe,
      boost::asio::dynamic_buffer(output),
      boost::asio::transfer_all(),
      boost::asio::redirect_error(boost::asio::use_awaitable, rx_pipe_error_code));

  co_return rx_pipe_error_code;
}

auto ProcessExecutor::Execute(const std::filesystem::path& command,
                              const std::vector<std::string>& args,
                              std::chrono::milliseconds timeout) const
    -> std::expected<std::string, Error> {
  boost::asio::io_context ioc;
  boost::asio::readable_pipe rx_pipe{ioc};
  std::string output;

  try {
    boost::process::process process(
        ioc,
        command.string(),
        args,
        boost::process::process_stdio{
            .in = {}, .out = rx_pipe, .err = rx_pipe});  // Запускаем io_context в фоне
    std::thread io_thread([&ioc]() -> void { ioc.run(); });

    auto read_pipe_future = co_spawn(ioc, ReadPipe(rx_pipe, output), boost::asio::use_future);

    auto future_status = read_pipe_future.wait_for(timeout);

    if (std::future_status::timeout == future_status) {
      process.terminate();
      ioc.stop();
      io_thread.join();
      throw boost::process::system_error(std::make_error_code(std::errc::timed_out), output);
    }

    const int process_exit_code{process.wait()};
    const auto rx_pipe_error_code = read_pipe_future.get();

    ioc.stop();
    io_thread.join();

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
