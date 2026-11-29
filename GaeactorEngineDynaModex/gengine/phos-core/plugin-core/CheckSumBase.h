#ifndef CHECKSUM_BASE_H
#define CHECKSUM_BASE_H

#include <QObject>
#include "PluginBase.h"
#include "aosk_core_export_global.h"
#include "AosKernelCommon.h"

namespace aos {

class AOS_KERNEL_CORE_EXPORT CheckSumBase : public PluginBase
{
    Q_OBJECT
public:
    explicit CheckSumBase(const QString& plugin_name, QObject *parent = nullptr);
    virtual ~CheckSumBase(){}
    virtual void test() = 0;
    virtual void apply_settings(const QJsonObject settings);

    /**
     * @brief checksum 校验算法实施API，此API被update和verify共同依赖，但由开发人员负责实现
     * @param start_index 校验起始索引，如果小于0，则表示从尾部开始计算索引
     * @param end_index 校验结束索引，如果小于0，则表示从尾部开始计算索引
     * @param frame 输入报文
     * @param msgkey_optional 报文识别key，大多数情况下，此字段都是无意义的，直接置空即可，但例如mavlink下，此字段不可为空
     * @param crc_value 计算校验值结果
     */
    virtual void checksum(const int start_index,
                          const int end_index,
                          const QByteArray& frame,
                          QByteArray msgkey_optional,
                          QByteArray& crc_value) = 0;

    /**
     * @brief reedit 参考refByteIndices修改targeByteIndices，写入frame
     * @param start_index 校验起始索引，如果小于0，则表示从尾部开始计算索引，例如-1表示最后一个
     * @param end_index 校验结束索引，如果小于0，则表示从尾部开始计算索引，例如-1表示最后一个
     * @param checksum_index 报文中校验位索引，如果小于0，则表示从尾部开始计算索引，例如-1表示最后一个
     * @param checksum_width 校验位宽度
     * @param msgkey_optional 报文识别key，大多数情况下，此字段都是无意义的，直接置空即可，但例如mavlink下，此字段不可为空
     * @param frame
     */
    void update(const int start_index,
                const int end_index,
                const int checksum_start_index,
                const int checksum_width,
                QByteArray& frame,
                QByteArray msgkey_optional);

    /**
     * @brief verify
     * @param frame 输入报文
     * @param start_index 校验起始索引，如果小于0，则表示从尾部开始计算索引
     * @param end_index 校验结束索引，如果小于0，则表示从尾部开始计算索引
     * @param checksum_index 报文中校验位索引，如果小于0，则表示从尾部开始计算索引，例如-1表示最后一个
     * @param checksum_width 校验位宽度
     * @param msgkey_optional 报文识别key，大多数情况下，此字段都是无意义的，直接置空即可，但例如mavlink下，此字段不可为空
     * @return 返回当前的报文是否符合checksum校验
     */
    bool verify(const int start_index,
                const int end_index,
                const int checksum_start_index,
                const int checksum_width,
                const QByteArray& frame,
                QByteArray msgkey_optional);

    /**
     * @brief target_bytes
     * @return
     */
    int target_bytes() const;

private:


    /**
     * @brief _init_target_bytes
     * 要求用户在实现接口时，初始化目标字节
     */
    virtual void _init_target_bytes() = 0;

protected:

    /**
     * @brief target_bytes_
     * 校验位字节宽度，只有符合目标字节宽度值的校验配置才可以正确配置到校验字节上
     */
    int target_bytes_;

};

}


#endif // CHECKSUM_BASE_H
