// Copyright(c) 2025.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#pragma once

#include <spdlog/business_logger_manager.h>

namespace spdlog {

inline BusinessLoggerManager &BusinessLoggerManager::instance() {
    static BusinessLoggerManager instance;
    return instance;
}

inline void BusinessLoggerManager::initialize(const filename_t &base_dir,
                                               size_t max_file_size,
                                               size_t max_files,
                                               bool console_output) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (initialized_) {
        return;
    }
    
    base_dir_ = base_dir;
    max_file_size_ = max_file_size;
    max_files_ = max_files;
    console_output_ = console_output;
    
    // 创建业务文件sink
    business_sink_ = std::make_shared<sinks::business_file_sink_mt>(
        base_dir_, max_file_size_, max_files_);
    business_sink_->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] %v");
    
    // 创建控制台sink(如果需要)
    if (console_output_) {
        console_sink_ = std::make_shared<sinks::stdout_color_sink_mt>();
        console_sink_->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [%n] %v");
    }
    
    // 创建各业务的logger
    create_logger_(BusinessType::ScreenRecord);
    create_logger_(BusinessType::DesktopOpen);
    create_logger_(BusinessType::KeyboardRecord);
    create_logger_(BusinessType::SoundRecord);
    
    initialized_ = true;
}

inline std::shared_ptr<logger> BusinessLoggerManager::get_logger(BusinessType biz_type) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    if (!initialized_) {
        initialize();
    }
    
    auto it = loggers_.find(biz_type);
    if (it != loggers_.end()) {
        return it->second;
    }
    return nullptr;
}

inline void BusinessLoggerManager::create_logger_(BusinessType biz_type) {
    std::string logger_name = get_logger_name_(biz_type);
    
    std::vector<std::shared_ptr<sinks::sink>> sink_list;
    sink_list.push_back(business_sink_);
    
    if (console_output_ && console_sink_) {
        sink_list.push_back(console_sink_);
    }
    
    auto logger = std::make_shared<spdlog::logger>(logger_name, sink_list.begin(), sink_list.end());
    logger->set_level(level::info);
    logger->flush_on(level::info);
    
    // 注册logger
    register_logger(logger);
    
    loggers_[biz_type] = logger;
}

inline std::string BusinessLoggerManager::get_logger_name_(BusinessType biz_type) {
    switch (biz_type) {
        case BusinessType::ScreenRecord:   return "screen_record";
        case BusinessType::DesktopOpen:    return "desktop_open";
        case BusinessType::KeyboardRecord: return "keyboard_record";
        case BusinessType::SoundRecord:    return "sound_record";
        default:                           return "unknown";
    }
}

inline std::string BusinessLoggerManager::get_business_name(BusinessType biz_type) {
    switch (biz_type) {
        case BusinessType::ScreenRecord:   return "录制屏幕";
        case BusinessType::DesktopOpen:    return "打开桌面";
        case BusinessType::KeyboardRecord: return "录制键盘";
        case BusinessType::SoundRecord:    return "录制声音";
        default:                           return "未知业务";
    }
}

inline void BusinessLoggerManager::rotate_logs(BusinessType biz_type) {
    if (business_sink_) {
        // 将BusinessType转换为sinks::BusinessType
        sinks::BusinessType sink_biz_type;
        switch (biz_type) {
            case BusinessType::ScreenRecord:   sink_biz_type = sinks::BusinessType::ScreenRecord; break;
            case BusinessType::DesktopOpen:    sink_biz_type = sinks::BusinessType::DesktopOpen; break;
            case BusinessType::KeyboardRecord: sink_biz_type = sinks::BusinessType::KeyboardRecord; break;
            case BusinessType::SoundRecord:    sink_biz_type = sinks::BusinessType::SoundRecord; break;
            default:                           sink_biz_type = sinks::BusinessType::ScreenRecord; break;
        }
        business_sink_->rotate_now(sink_biz_type);
    }
}

inline void BusinessLoggerManager::flush_all() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto &pair : loggers_) {
        if (pair.second) {
            pair.second->flush();
        }
    }
}

inline void BusinessLoggerManager::shutdown() {
    std::lock_guard<std::mutex> lock(mutex_);
    loggers_.clear();
    business_sink_.reset();
    console_sink_.reset();
    initialized_ = false;
    spdlog::shutdown();
}

}  // namespace spdlog
