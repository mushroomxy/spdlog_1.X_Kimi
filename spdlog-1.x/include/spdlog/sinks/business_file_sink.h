// Copyright(c) 2025.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#pragma once

#include <spdlog/details/file_helper.h>
#include <spdlog/details/null_mutex.h>
#include <spdlog/sinks/base_sink.h>

#include <mutex>
#include <string>
#include <unordered_map>
#include <memory>

namespace spdlog {
namespace sinks {

// 业务类型枚举
enum class BusinessType {
    ScreenRecord,   // 录制屏幕
    DesktopOpen,    // 打开桌面
    KeyboardRecord, // 录制键盘
    SoundRecord     // 录制声音
};

// 业务日志轮转sink - 为每个业务类型创建独立的轮转日志文件
template <typename Mutex>
class business_file_sink final : public base_sink<Mutex> {
public:
    // max_size: 单个文件最大大小(字节), max_files: 最多保留文件数
    business_file_sink(const filename_t &base_dir,
                       std::size_t max_size = 30 * 1024 * 1024,  // 默认30MB
                       std::size_t max_files = 3,
                       const file_event_handlers &event_handlers = {});
    
    // 获取指定业务类型的日志文件名
    static filename_t calc_filename(const filename_t &base_dir, BusinessType biz_type, std::size_t index);
    
    // 获取业务类型对应的logger名称
    static std::string get_business_logger_name(BusinessType biz_type);
    
    // 立即轮转指定业务类型的日志
    void rotate_now(BusinessType biz_type);

protected:
    void sink_it_(const details::log_msg &msg) override;
    void flush_() override;

private:
    // 获取或创建业务对应的file_helper
    details::file_helper &get_file_helper_(BusinessType biz_type);
    
    // 轮转指定业务类型的日志文件
    void rotate_(BusinessType biz_type);
    
    // 重命名文件
    bool rename_file_(const filename_t &src_filename, const filename_t &target_filename);
    
    // 从日志消息中提取业务类型(通过logger名称)
    BusinessType extract_business_type_(const details::log_msg &msg);

    filename_t base_dir_;
    std::size_t max_size_;
    std::size_t max_files_;
    file_event_handlers event_handlers_;
    
    // 每个业务类型对应一个file_helper和当前大小
    std::unordered_map<BusinessType, std::unique_ptr<details::file_helper>> file_helpers_;
    std::unordered_map<BusinessType, std::size_t> current_sizes_;
};

using business_file_sink_mt = business_file_sink<std::mutex>;
using business_file_sink_st = business_file_sink<details::null_mutex>;

}  // namespace sinks

//
// factory functions
//
template <typename Factory = spdlog::synchronous_factory>
std::shared_ptr<logger> business_logger_mt(const std::string &logger_name,
                                           const filename_t &base_dir,
                                           size_t max_file_size = 30 * 1024 * 1024,
                                           size_t max_files = 3,
                                           const file_event_handlers &event_handlers = {}) {
    return Factory::template create<sinks::business_file_sink_mt>(
        logger_name, base_dir, max_file_size, max_files, event_handlers);
}

template <typename Factory = spdlog::synchronous_factory>
std::shared_ptr<logger> business_logger_st(const std::string &logger_name,
                                           const filename_t &base_dir,
                                           size_t max_file_size = 30 * 1024 * 1024,
                                           size_t max_files = 3,
                                           const file_event_handlers &event_handlers = {}) {
    return Factory::template create<sinks::business_file_sink_st>(
        logger_name, base_dir, max_file_size, max_files, event_handlers);
}

}  // namespace spdlog

#ifdef SPDLOG_HEADER_ONLY
#include "business_file_sink-inl.h"
#endif
