// Copyright(c) 2025.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#pragma once

#include <spdlog/spdlog.h>
#include <spdlog/sinks/business_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <mutex>

namespace spdlog {

// 业务类型枚举
enum class BusinessType {
    ScreenRecord,   // 录制屏幕
    DesktopOpen,    // 打开桌面
    KeyboardRecord, // 录制键盘
    SoundRecord     // 录制声音
};

// 业务日志管理器 - 统一管理各业务的日志记录
class BusinessLoggerManager {
public:
    // 单例模式
    static BusinessLoggerManager &instance();
    
    // 初始化日志系统
    // base_dir: 日志文件存放目录
    // max_file_size: 单个日志文件最大大小(字节),默认30MB
    // max_files: 最多保留的日志文件数,默认3个
    // console_output: 是否同时输出到控制台
    void initialize(const filename_t &base_dir = "logs",
                    size_t max_file_size = 30 * 1024 * 1024,
                    size_t max_files = 3,
                    bool console_output = true);
    
    // 获取指定业务类型的logger
    std::shared_ptr<logger> get_logger(BusinessType biz_type);
    
    // 快捷日志方法 - 录制屏幕
    template <typename... Args>
    void log_screen_record(level::level_enum lvl, format_string_t<Args...> fmt, Args &&...args);
    
    template <typename... Args>
    void info_screen_record(format_string_t<Args...> fmt, Args &&...args);
    
    template <typename... Args>
    void error_screen_record(format_string_t<Args...> fmt, Args &&...args);
    
    // 快捷日志方法 - 打开桌面
    template <typename... Args>
    void log_desktop_open(level::level_enum lvl, format_string_t<Args...> fmt, Args &&...args);
    
    template <typename... Args>
    void info_desktop_open(format_string_t<Args...> fmt, Args &&...args);
    
    template <typename... Args>
    void error_desktop_open(format_string_t<Args...> fmt, Args &&...args);
    
    // 快捷日志方法 - 录制键盘
    template <typename... Args>
    void log_keyboard_record(level::level_enum lvl, format_string_t<Args...> fmt, Args &&...args);
    
    template <typename... Args>
    void info_keyboard_record(format_string_t<Args...> fmt, Args &&...args);
    
    template <typename... Args>
    void error_keyboard_record(format_string_t<Args...> fmt, Args &&...args);
    
    // 快捷日志方法 - 录制声音
    template <typename... Args>
    void log_sound_record(level::level_enum lvl, format_string_t<Args...> fmt, Args &&...args);
    
    template <typename... Args>
    void info_sound_record(format_string_t<Args...> fmt, Args &&...args);
    
    template <typename... Args>
    void error_sound_record(format_string_t<Args...> fmt, Args &&...args);
    
    // 手动触发指定业务类型的日志轮转
    void rotate_logs(BusinessType biz_type);
    
    // 刷新所有日志
    void flush_all();
    
    // 关闭所有日志
    void shutdown();
    
    // 获取业务类型名称
    static std::string get_business_name(BusinessType biz_type);

private:
    BusinessLoggerManager() = default;
    ~BusinessLoggerManager() = default;
    
    BusinessLoggerManager(const BusinessLoggerManager &) = delete;
    BusinessLoggerManager &operator=(const BusinessLoggerManager &) = delete;
    
    // 获取logger名称
    std::string get_logger_name_(BusinessType biz_type);
    
    // 创建logger
    void create_logger_(BusinessType biz_type);

    bool initialized_ = false;
    filename_t base_dir_;
    size_t max_file_size_ = 30 * 1024 * 1024;
    size_t max_files_ = 3;
    bool console_output_ = true;
    
    std::unordered_map<BusinessType, std::shared_ptr<logger>> loggers_;
    std::shared_ptr<sinks::business_file_sink_mt> business_sink_;
    std::shared_ptr<sinks::stdout_color_sink_mt> console_sink_;
    
    std::mutex mutex_;
};

// 模板函数实现
template <typename... Args>
void BusinessLoggerManager::log_screen_record(level::level_enum lvl, format_string_t<Args...> fmt, Args &&...args) {
    auto logger = get_logger(BusinessType::ScreenRecord);
    if (logger) {
        logger->log(lvl, fmt, std::forward<Args>(args)...);
    }
}

template <typename... Args>
void BusinessLoggerManager::info_screen_record(format_string_t<Args...> fmt, Args &&...args) {
    log_screen_record(level::info, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
void BusinessLoggerManager::error_screen_record(format_string_t<Args...> fmt, Args &&...args) {
    log_screen_record(level::err, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
void BusinessLoggerManager::log_desktop_open(level::level_enum lvl, format_string_t<Args...> fmt, Args &&...args) {
    auto logger = get_logger(BusinessType::DesktopOpen);
    if (logger) {
        logger->log(lvl, fmt, std::forward<Args>(args)...);
    }
}

template <typename... Args>
void BusinessLoggerManager::info_desktop_open(format_string_t<Args...> fmt, Args &&...args) {
    log_desktop_open(level::info, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
void BusinessLoggerManager::error_desktop_open(format_string_t<Args...> fmt, Args &&...args) {
    log_desktop_open(level::err, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
void BusinessLoggerManager::log_keyboard_record(level::level_enum lvl, format_string_t<Args...> fmt, Args &&...args) {
    auto logger = get_logger(BusinessType::KeyboardRecord);
    if (logger) {
        logger->log(lvl, fmt, std::forward<Args>(args)...);
    }
}

template <typename... Args>
void BusinessLoggerManager::info_keyboard_record(format_string_t<Args...> fmt, Args &&...args) {
    log_keyboard_record(level::info, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
void BusinessLoggerManager::error_keyboard_record(format_string_t<Args...> fmt, Args &&...args) {
    log_keyboard_record(level::err, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
void BusinessLoggerManager::log_sound_record(level::level_enum lvl, format_string_t<Args...> fmt, Args &&...args) {
    auto logger = get_logger(BusinessType::SoundRecord);
    if (logger) {
        logger->log(lvl, fmt, std::forward<Args>(args)...);
    }
}

template <typename... Args>
void BusinessLoggerManager::info_sound_record(format_string_t<Args...> fmt, Args &&...args) {
    log_sound_record(level::info, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
void BusinessLoggerManager::error_sound_record(format_string_t<Args...> fmt, Args &&...args) {
    log_sound_record(level::err, fmt, std::forward<Args>(args)...);
}

}  // namespace spdlog

#ifdef SPDLOG_HEADER_ONLY
#include "business_logger_manager-inl.h"
#endif
