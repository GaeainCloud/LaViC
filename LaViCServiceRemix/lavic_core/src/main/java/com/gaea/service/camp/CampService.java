package com.gaea.service.camp;



import com.gaea.camp.pojo.Camp;
import com.gaea.cmo.util.ResponseResult;
import com.gaea.user.pojo.LoginUser;

import java.util.List;

/**
 * @Description 参与方服务接口
 * @Author lrr
 * @Date 2024 /2/5 17:02
 */
public interface CampService {

    Camp saveCamp(Camp camp);

    List<Camp> getAllCamp();

    Camp getCampByCampId(String campSig);

    Camp getCampByCampName(String agentCampName);

    ResponseResult deleteCampByCampId(String campSig);

    Camp getBuiltInCamp();

    LoginUser getLoginUser(String userId);

    ResponseResult updateCamp(Camp camp);
}
