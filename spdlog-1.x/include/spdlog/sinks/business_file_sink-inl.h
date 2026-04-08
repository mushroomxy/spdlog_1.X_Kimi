// Copyright(c) 2025.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#pragma once

#include <spdlog/sinks/business_file_sink.h>
#include <spdlog/common.h>
#include <spdlog/details/os.h>

#include <string>
#include <cerrno>
#include <chrono>
#include <ctime>

namespace spdlog {
namespace sinks {

// 获取业务类型对应的文件名前缀
static std::string get_business_prefix(BusinessType biz_type) {
    switch (biz_type) {
        case BusinessType::ScreenRecord:   return "screen_record";
        case BusinessType::DesktopOpen:    return "desktop_open";
        case BusinessType::KeyboardRecord: return "keyboard_record";
        case BusinessType::SoundRecord:    return "sound_record";
        default:                           return "unknown";
    }
}

// 从logger名称解析业务类型
static BusinessType parse_business_type(const std::string &logger_name) {
    if (logger_name.find("screen_record") != std::string::npos) {
        return BusinessType::ScreenRecord;
    } else if (logger_name.find("desktop_open") != std::string::npos) {
        return BusinessType::DesktopOpen;
    } else if (logger_name.find("keyboard_record") != std::string::npos) {
        return BusinessType::KeyboardRecord;
    } else if (logger_name.find("sound_record") != std::string::npos) {
        return BusinessType::SoundRecord;
    }
    // 默认返回屏幕录制
    return BusinessType::ScreenRecord;
}

// 路径拼接辅助函数
static filename_t path_join_impl(const filename_t &dir, const filename_t &filename) {
    if (dir.empty()) {
        return filename;
    }
    
    // 检查目录结尾是否已经有分隔符
    bool has_sep = false;
    for (auto sep : details::os::folder_seps_filename) {
        if (sep != '\0' && dir.back() == sep) {
            has_sep = true;
            break;
        }
    }
    
    if (has_sep) {
        return dir + filename;
    } else {
        // 使用第一个分隔符
        return dir + details::os::folder_seps_filename[0] + filename;
    }
}

template <typename Mutex>
business_file_sink<Mutex>::business_file_sink(const filename_t &base_dir,
                                               std::size_t max_size,
                                               std::size_t max_files,
                                               const file_event_handlers &event_handlers)
    : base_dir_(base_dir),
      max_size_(max_size),
      max_files_(max_files),
      event_handlers_(event_handlers) {
    // 确保基础目录存在
    details::os::create_dir(base_dir_);
}

template <typename Mutex>
filename_t business_file_sink<Mutex>::calc_filename(const filename_t &base_dir, BusinessType biz_type, std::size_t index) {
    std::string prefix = get_business_prefix(biz_type);
    filename_t filename;
    
    if (index == 0) {
        filename = path_join_impl(base_dir, SPDLOG_FILENAME_T("") + prefix + SPDLOG_FILENAME_T(".log"));
    } else {
        filename = path_join_impl(base_dir, SPDLOG_FILENAME_T("") + prefix + SPDLOG_FILENAME_T(".") + std::to_string(index) + SPDLOG_FILENAME_T(".log"));
    }
    return filename;
}

template <typename Mutex>
std::string business_file_sink<Mutex>::get_business_logger_name(BusinessType biz_type) {
    switch (biz_type) {
        case BusinessType::ScreenRecord:   return "screen_record";
        case BusinessType::DesktopOpen:    return "desktop_open";
        case BusinessType::KeyboardRecord: return "keyboard_record";
        case BusinessType::SoundRecord:    return "sound_record";
        default:                           return "unknown";
    }
}

template <typename Mutex>
details::file_helper &business_file_sink<Mutex>::get_file_helper_(BusinessType biz_type) {
    auto it = file_helpers_.find(biz_type);
    if (it == file_helpers_.end()) {
        // 创建新的file_helper
        auto helper = std::make_unique<details::file_helper>(event_handlers_);
        filename_t filename = calc_filename(base_dir_, biz_type, 0);
        helper->open(filename, false);  // truncate=false, append mode
        
        // 获取当前文件大小
        auto size = helper->size();
        current_sizes_[biz_type] = static_cast<std::size_t>(size);
        
        auto &ref = *helper;
        file_helpers_[biz_type] = std::move(helper);
        return ref;
    }
    return *(it->second);
}

template <typename Mutex>
void business_file_sink<Mutex>::sink_it_(const details::log_msg &msg) {
    // 从logger名称提取业务类型
    BusinessType biz_type = extract_business_type_(msg);
    
    // 获取对应业务的file_helper
    details::file_helper &helper = get_file_helper_(biz_type);
    
    // 格式化消息
    memory_buf_t formatted;
    base_sink<Mutex>::formatter_->format(msg, formatted);
    
    // 计算消息大小
    std::size_t msg_size = formatted.size();
    
    // 检查是否需要轮转
    if (current_sizes_[biz_type] + msg_size > max_size_) {
        rotate_(biz_type);
        // 重新获取file_helper(rotate_会重置它)
        details::file_helper &new_helper = get_file_helper_(biz_type);
        new_helper.write(formatted);
        current_sizes_[biz_type] = msg_size;
    } else {
        helper.write(formatted);
        current_sizes_[biz_type] += msg_size;
    }
}

template <typename Mutex>
void business_file_sink<Mutex>::flush_() {
    for (auto &pair : file_helpers_) {
        if (pair.second) {
            pair.second->flush();
        }
    }
}

template <typename Mutex>
void business_file_sink<Mutex>::rotate_(BusinessType biz_type) {
    // 关闭当前文件
    auto it = file_helpers_.find(biz_type);
    if (it != file_helpers_.end()) {
        it->second->close();
        it->second.reset();
    }
    
    // 轮转文件: log.2 -> log.3, log.1 -> log.2, log -> log.1
    for (std::size_t i = max_files_; i > 0; --i) {
        filename_t src = calc_filename(base_dir_, biz_type, i - 1);
        if (!details::os::path_exists(src)) {
            continue;
        }
        filename_t target = calc_filename(base_dir_, biz_type, i);
        
        rename_file_(src, target);
    }
    
    // 重置当前大小
    current_sizes_[biz_type] = 0;
}

template <typename Mutex>
void business_file_sink<Mutex>::rotate_now(BusinessType biz_type) {
    std::lock_guard<Mutex> lock(base_sink<Mutex>::mutex_);
    rotate_(biz_type);
}

template <typename Mutex>
bool business_file_sink<Mutex>::rename_file_(const filename_t &src_filename, const filename_t &target_filename) {
    // 如果目标文件存在,先删除
    (void)details::os::remove(target_filename);
    
    return details::os::rename(src_filename, target_filename) == 0;
}

template <typename Mutex>
BusinessType business_file_sink<Mutex>::extract_business_type_(const details::log_msg &msg) {
    // 从logger名称提取业务类型
    std::string logger_name(msg.logger_name.data(), msg.logger_name.size());
    return parse_business_type(logger_name);
}

}  // namespace sinks
}  // namespace spdlog
