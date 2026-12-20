#pragma once

#include <fstream>
#include <mutex>
#include <string>
#include <string_view>

#define LOG_DEBUG(msg) bl::Logger::getInstance().log(bl::LogLevel::DEBUG, msg)
#define LOG_INFO(msg) bl::Logger::getInstance().log(bl::LogLevel::INFO, msg);
#define LOG_WARN(msg) bl::Logger::getInstance().log(bl::LogLevel::WARN, msg);
#define LOG_ERROR(msg) bl::Logger::getInstance().log(bl::LogLevel::ERROR, msg);

namespace bl {

enum class LogLevel {
	DEBUG,
	INFO,
	WARN,
	ERROR
};

class Logger {
  public:
	static Logger &getInstance() noexcept;
	Logger(const Logger &)            = delete;
	Logger &operator=(const Logger &) = delete;
	void    setOutputFile(const std::string &filename);
	void    log(LogLevel level, std::string_view message);

  private:
	Logger() = default;
	~Logger();
	std::ofstream    m_fileStream;
	std::mutex       m_mutex;
	std::string_view levelToString(LogLevel level);
	std::string      formatLog(LogLevel level, std::string_view message);

	static Logger *instance;
};

} // namespace bl
