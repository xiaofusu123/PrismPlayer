#pragma once

#include <string>
#include <system_error>
#include <type_traits>
#include <variant>

namespace Prism::Adapter {

/**
 * @enum ErrorCode
 * @brief Adapter 层错误码
 * @note 取值按模块分段，便于扩展且互不占用：配置 1–99、数据库 101–199、
 *       加密 201–299、文件 301–399、网络 401–499、通用 901–999。
 */
enum class ErrorCode { // error value  ev
    // ---- 配置（1–99）----
    CONFIG_FILE_MISSING = 1,     /**< 配置文件不存在 */
    CONFIG_PARSE_FAILED,         /**< JSON 解析失败 */
    CONFIG_TYPE_MISMATCH,        /**< 类型与期望不符 */
    CONFIG_SERIALIZATION_FAILED, /**< 序列化失败（如非法 UTF-8） */
    CONFIG_WRITE_FAILED,         /**< 落盘或原子替换失败 */

    // ---- 数据库（101–199）----
    DB_OPEN_FAILED = 101,  /**< 打开数据库失败 */
    DB_QUERY_FAILED,       /**< 查询或执行失败 */
    DB_TRANSACTION_FAILED, /**< 事务提交或回滚失败 */

    // ---- 加密（201–299）----
    CRYPTO_KEY_INVALID = 201, /**< 密钥无效 */
    CRYPTO_ENCRYPT_FAILED,    /**< 加密失败 */
    CRYPTO_DECRYPT_FAILED,    /**< 解密失败 */
    CRYPTO_HASH_MISMATCH,     /**< 哈希校验不一致 */

    // ---- 文件（301–399）----
    FILE_OPEN_FAILED = 301, /**< 打开文件失败 */
    FILE_READ_FAILED,       /**< 读取失败 */
    FILE_WRITE_FAILED,      /**< 写入失败 */
    FILE_PATH_INVALID,      /**< 路径非法 */

    // ---- 网络（401–499）----
    NETWORK_CONNECT_FAILED = 401, /**< 连接失败 */
    NETWORK_TIMEOUT,              /**< 连接或读写超时 */
    NETWORK_PROTOCOL_ERROR,       /**< 协议错误 */

    // ---- 通用（901–999）----
    INVALID_ARGUMENT = 901, /**< 参数非法 */
    UNKNOWN = 999,          /**< 未归类错误 */
};

/**
 * @class AdapterError
 * @brief Adapter 层错误类别，错误值到可读描述的映射集中在这里
 * @note 单例，通过 get_instance() 获取。继承 std::error_category，才能被
 *       std::error_code / std::system_error 直接接受。
 */
class AdapterError : public std::error_category {
  public:
    /** @brief 类别名，出现在 std::error_code 的诊断输出里 */
    [[nodiscard]] const char* name() const noexcept override { return "adapter"; }

    /** @brief 把错误值翻成可读描述；未登记的值走通用描述 */
    [[nodiscard]] std::string message(int ev) const override {
        switch (static_cast<ErrorCode>(ev)) {
        case ErrorCode::CONFIG_FILE_MISSING:
            return "config file missing";
        case ErrorCode::CONFIG_PARSE_FAILED:
            return "config parse failed";
        case ErrorCode::CONFIG_TYPE_MISMATCH:
            return "config type mismatch";
        case ErrorCode::CONFIG_SERIALIZATION_FAILED:
            return "config serialization failed";
        case ErrorCode::CONFIG_WRITE_FAILED:
            return "config write failed";

        case ErrorCode::DB_OPEN_FAILED:
            return "database open failed";
        case ErrorCode::DB_QUERY_FAILED:
            return "database query failed";
        case ErrorCode::DB_TRANSACTION_FAILED:
            return "database transaction failed";

        case ErrorCode::CRYPTO_KEY_INVALID:
            return "crypto key invalid";
        case ErrorCode::CRYPTO_ENCRYPT_FAILED:
            return "crypto encrypt failed";
        case ErrorCode::CRYPTO_DECRYPT_FAILED:
            return "crypto decrypt failed";
        case ErrorCode::CRYPTO_HASH_MISMATCH:
            return "crypto hash mismatch";

        case ErrorCode::FILE_OPEN_FAILED:
            return "file open failed";
        case ErrorCode::FILE_READ_FAILED:
            return "file read failed";
        case ErrorCode::FILE_WRITE_FAILED:
            return "file write failed";
        case ErrorCode::FILE_PATH_INVALID:
            return "file path invalid";

        case ErrorCode::NETWORK_CONNECT_FAILED:
            return "network connect failed";
        case ErrorCode::NETWORK_TIMEOUT:
            return "network timeout";
        case ErrorCode::NETWORK_PROTOCOL_ERROR:
            return "network protocol error";

        case ErrorCode::INVALID_ARGUMENT:
            return "invalid argument";
        case ErrorCode::UNKNOWN:
        default:
            return "unknown adapter error";
        }
    }

    /** @brief 取全局唯一的错误类别实例 */
    static AdapterError& get_instance() {
        static AdapterError m_instance;
        return m_instance;
    }
};

/**
 * @brief 把错误码与错误类别组合成 std::system_error
 * @param ev 错误值
 * @param ec 错误类别，通常传 get_instance()
 * @return 可直接放进 std::variant，也可在需要时 throw
 */
inline std::system_error make_error_code(ErrorCode ev, AdapterError& ec) {
    return std::system_error(std::error_code(static_cast<int>(ev), ec));
}

/**
 * @brief 标准 error_code 协议：让 ErrorCode 可直接转成 std::error_code
 */
inline std::error_code make_error_code(ErrorCode ev) noexcept {
    return std::error_code(static_cast<int>(ev), AdapterError::get_instance());
}

/**
 * @brief 示例：用 variant 表达失败结果，不抛异常（仅演示返回形态，未做开方）
 * @param n 输入的整数
 * @return 成功返回 n 本身；n < 0 时为携带 ErrorCode::INVALID_ARGUMENT 的 system_error
 */
inline std::variant<int, std::system_error> sqart(int n) {
    if (n < 0) {
        return make_error_code(ErrorCode::INVALID_ARGUMENT, AdapterError::get_instance());
    }

    return n;
}

} // namespace Prism::Adapter

namespace std {

/**
 * @brief 让 ErrorCode 满足 std::is_error_code_enum 协议
 */
template <> struct is_error_code_enum<Prism::Adapter::ErrorCode> : true_type {};

} // namespace std
