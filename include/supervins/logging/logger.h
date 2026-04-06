#pragma once

#include <string>
#include <cstdio>
#include <cstdarg>
#include <mutex>
#include <fstream>
#include <chrono>
#include <iomanip>
#include <sstream>

#ifdef _WIN32
// Windows会定义DEBUG和ERROR宏，需要undef
#ifdef DEBUG
#undef DEBUG
#endif
#ifdef ERROR
#undef ERROR
#endif
#include <windows.h>
#else
#include <cstring>
#endif

namespace supervins {

enum class LogLevel {
    SV_DEBUG = 0,
    SV_INFO = 1,
    SV_WARN = 2,
    SV_ERROR = 3,
    SV_FATAL = 4
};

class Logger {
public:
    static Logger& instance() {
        static Logger inst;
        return inst;
    }

    void set_min_level(LogLevel level) {
        std::lock_guard<std::mutex> lock(mutex_);
        min_level_ = level;
    }

    void set_log_file(const std::string& path) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (log_file_.is_open()) {
            log_file_.close();
        }
        log_file_.open(path, std::ios::out | std::ios::app);
    }

    void log(LogLevel level, const char* file, int line, const char* fmt, ...) {
        if (level < min_level_) return;

        std::lock_guard<std::mutex> lock(mutex_);

        // 获取时间戳
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        std::stringstream ss;
        ss << std::put_time(std::localtime(&time), "%H:%M:%S");

        // 日志级别字符串
        const char* level_str = "";
        const char* color_code = "";
        switch (level) {
            case LogLevel::SV_DEBUG: level_str = "DEBUG"; color_code = "\033[36m"; break;
            case LogLevel::SV_INFO:  level_str = "INFO "; color_code = "\033[32m"; break;
            case LogLevel::SV_WARN:  level_str = "WARN "; color_code = "\033[33m"; break;
            case LogLevel::SV_ERROR: level_str = "ERROR"; color_code = "\033[31m"; break;
            case LogLevel::SV_FATAL: level_str = "FATAL"; color_code = "\033[35m"; break;
        }

        // 提取文件名
        const char* filename = file;
        const char* p = file;
        while (*p) {
            if (*p == '/' || *p == '\\') {
                filename = p + 1;
            }
            p++;
        }

        // 格式化消息
        va_list args;
        va_start(args, fmt);
        char msg_buf[2048];
#ifdef _WIN32
        _vsnprintf_s(msg_buf, sizeof(msg_buf), _TRUNCATE, fmt, args);
#else
        vsnprintf(msg_buf, sizeof(msg_buf), fmt, args);
#endif
        va_end(args);

        // 输出到控制台
#ifdef _WIN32
        // Windows颜色处理（简化版，不依赖ANSI）
        printf("[%s] [%s] %s:%d %s\n", ss.str().c_str(), level_str, filename, line, msg_buf);
#else
        printf("%s[%s] [%s] %s:%d %s\033[0m\n", color_code, ss.str().c_str(), level_str, filename, line, msg_buf);
#endif

        // 输出到文件
        if (log_file_.is_open()) {
            log_file_ << "[" << ss.str() << "] [" << level_str << "] " 
                     << filename << ":" << line << " " << msg_buf << std::endl;
        }

        // FATAL级别退出
        if (level == LogLevel::SV_FATAL) {
            fflush(stdout);
            if (log_file_.is_open()) log_file_.flush();
            std::exit(1);
        }
    }

    void debug(const char* file, int line, const char* fmt, ...) {
        va_list args;
        va_start(args, fmt);
        char msg_buf[2048];
#ifdef _WIN32
        _vsnprintf_s(msg_buf, sizeof(msg_buf), _TRUNCATE, fmt, args);
#else
        vsnprintf(msg_buf, sizeof(msg_buf), fmt, args);
#endif
        va_end(args);
        log(LogLevel::SV_DEBUG, file, line, "%s", msg_buf);
    }

    void info(const char* file, int line, const char* fmt, ...) {
        va_list args;
        va_start(args, fmt);
        char msg_buf[2048];
#ifdef _WIN32
        _vsnprintf_s(msg_buf, sizeof(msg_buf), _TRUNCATE, fmt, args);
#else
        vsnprintf(msg_buf, sizeof(msg_buf), fmt, args);
#endif
        va_end(args);
        log(LogLevel::SV_INFO, file, line, "%s", msg_buf);
    }

    void warn(const char* file, int line, const char* fmt, ...) {
        va_list args;
        va_start(args, fmt);
        char msg_buf[2048];
#ifdef _WIN32
        _vsnprintf_s(msg_buf, sizeof(msg_buf), _TRUNCATE, fmt, args);
#else
        vsnprintf(msg_buf, sizeof(msg_buf), fmt, args);
#endif
        va_end(args);
        log(LogLevel::SV_WARN, file, line, "%s", msg_buf);
    }

    void error(const char* file, int line, const char* fmt, ...) {
        va_list args;
        va_start(args, fmt);
        char msg_buf[2048];
#ifdef _WIN32
        _vsnprintf_s(msg_buf, sizeof(msg_buf), _TRUNCATE, fmt, args);
#else
        vsnprintf(msg_buf, sizeof(msg_buf), fmt, args);
#endif
        va_end(args);
        log(LogLevel::SV_ERROR, file, line, "%s", msg_buf);
    }

    void fatal(const char* file, int line, const char* fmt, ...) {
        va_list args;
        va_start(args, fmt);
        char msg_buf[2048];
#ifdef _WIN32
        _vsnprintf_s(msg_buf, sizeof(msg_buf), _TRUNCATE, fmt, args);
#else
        vsnprintf(msg_buf, sizeof(msg_buf), fmt, args);
#endif
        va_end(args);
        log(LogLevel::SV_FATAL, file, line, "%s", msg_buf);
    }

    void assert_check(bool condition, const char* file, int line, const char* expr) {
        if (!condition) {
            log(LogLevel::SV_FATAL, file, line, "Assertion failed: %s", expr);
        }
    }

private:
    Logger() : min_level_(LogLevel::SV_DEBUG) {}
    ~Logger() {
        if (log_file_.is_open()) {
            log_file_.close();
        }
    }

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    LogLevel min_level_;
    std::mutex mutex_;
    std::ofstream log_file_;
};

} // namespace supervins

// 便捷宏
#define SV_LOG_DEBUG(...) supervins::Logger::instance().debug(__FILE__, __LINE__, __VA_ARGS__)
#define SV_LOG_INFO(...)  supervins::Logger::instance().info(__FILE__, __LINE__, __VA_ARGS__)
#define SV_LOG_WARN(...)  supervins::Logger::instance().warn(__FILE__, __LINE__, __VA_ARGS__)
#define SV_LOG_ERROR(...) supervins::Logger::instance().error(__FILE__, __LINE__, __VA_ARGS__)
#define SV_LOG_FATAL(...) supervins::Logger::instance().fatal(__FILE__, __LINE__, __VA_ARGS__)
#define SV_ASSERT(expr)   supervins::Logger::instance().assert_check((expr), __FILE__, __LINE__, #expr)
