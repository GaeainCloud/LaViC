package com.gaea.doe.redis;


import lombok.Data;

import java.util.Objects;

/**
 * The type Ooda status.
 */
@Data
public class OODAStatus {
    /**
     * * 状态：
     * add_by_single_tirgger
     * 新增单次触发的边信息  对应的ooda【单次触发的边信息，目前均为此，例如发射a_launch / 爆炸 a_explode / 生命周期结束 a_lifeend / 目标指派 d_handletarget 】
     * add_by_period_tirgger
     * 新增周期触发的边信息  对应的ooda【被感知 o1_senseby / 敌我识别请求 o2_iffrequest / 敌我识别响应 o2_iffresponse / 拦截 a_intercept / 压制 a_suppress / 干扰 a_interfere】
     * update_by_single_tirgger
     * 更新单次触发的边信息【暂无 不做更新】
     * update_by_period_tirgger
     * 更新周期触发的边信息  对应的ooda【被感知 o1_senseby / 敌我识别请求 o2_iffrequest / 敌我识别响应 o2_iffresponse / 拦截 a_intercept / 压制 a_suppress / 干扰 a_interfere】
     * remove_by_single_tirgger
     * 移除单次触发的边信息【暂无 不做清理】
     * remove_by_period_tirgger
     * 移除周期触发的边信息  对应的ooda【被感知 o1_senseby / 敌我识别请求 o2_iffrequest / 敌我识别响应 o2_iffresponse / 拦截 a_intercept / 压制 a_suppress / 干扰 a_interfere】*
     */
    private String ooda_status;

    /**
     * * 关系、边
     */
    private String ooda_type_fieldkey ;



    /**
     * *起始点终止点
     * src_dst_hashkey：ooda_/224826586061196839/223893773738786822 用 / 分隔，第二个是边的起始src ，第三个边的终止 dst
     */
    private String src_dst_hashkey ;


    /**
     * 结束内容
     * @param o
     * @return
     */
    private String ooda_status_content ;


    @Override
    public boolean equals(Object o) {
        if (this == o) return true;
        if (o == null || getClass() != o.getClass()) return false;
        OODAStatus that = (OODAStatus) o;
        return Objects.equals(ooda_status, that.ooda_status) && Objects.equals(ooda_type_fieldkey, that.ooda_type_fieldkey) && Objects.equals(src_dst_hashkey, that.src_dst_hashkey);
    }

    @Override
    public int hashCode() {
        return Objects.hash(ooda_status, ooda_type_fieldkey, src_dst_hashkey);
    }

}
