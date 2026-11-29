package com.gaea.service.rlconfig;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.rlconfig.pojo.ProtoField;

/**
 * ProtoFieldService
 * <p>
 * @author LRR
 * @since 2026/1/21
 */
public interface ProtoFieldService {
    ResponseResult getAllProtoField(String protoName, String fieldName, String pageNum, String pageSize);

    ResponseResult getProtoFieldById(String fieldSig);

    ResponseResult saveField(ProtoField protoField);

    ResponseResult updateField(ProtoField protoField);
}
