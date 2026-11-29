package com.gaea.cmo.util;


import com.gaea.cmo.pojo.Audit;
import com.gaea.user.pojo.LoginUser;

/**
 * AuditUtil
 * <p>
 *
 * @Description: TODO
 * @author：LRR
 * @date：2025/1/13
 */
public class AuditUtil {
    public static Audit setCreateAudit(LoginUser loginUser, Audit audit) {
        if(audit == null) {
            audit = new Audit();
        }
        audit.setCreatedBy(loginUser.getName()+ "(" +loginUser.getUsername() + ")");
        audit.setCreatedOn(TimeUtil.getCurrentTime());
        audit.setCreatedById(loginUser.getId());
        audit.setUpdatedBy(loginUser.getName() + "(" +loginUser.getUsername() + ")");
        audit.setUpdatedOn(TimeUtil.getCurrentTime());
        audit.setUpdatedById(loginUser.getId());
        return audit;
    }

    public static Audit setStartAudit(LoginUser loginUser, Audit audit) {
        if(audit == null) {
            audit = new Audit();
        }
        audit.setStartBy(loginUser.getName()+ "(" +loginUser.getUsername() + ")");
        audit.setStartById(loginUser.getId());
        audit.setStartTime(TimeUtil.getCurrentTime());
        return audit;
    }


    public static Audit setUpdateAudit(LoginUser loginUser, Audit audit) {
        if(audit == null) {
            audit = new Audit();
        }
        audit.setUpdatedBy(loginUser.getName()+ "(" +loginUser.getUsername() + ")");
        audit.setUpdatedOn(TimeUtil.getCurrentTime());
        audit.setUpdatedById(loginUser.getId());
        return audit;
    }


    public static Audit setStopAudit(LoginUser loginUser, Audit audit) {
        if(audit == null) {
            audit = new Audit();
        }
        audit.setStopBy(loginUser.getName()+ "(" +loginUser.getUsername() + ")");
        audit.setStopTime(TimeUtil.getCurrentTime());
        audit.setStopById(loginUser.getId());
        return audit;
    }
}
