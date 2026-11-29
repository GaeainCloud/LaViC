package com.gaea.service.doe;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.gaeactor.Review;
import com.gaea.doe.gaeactor.SimulationCtrl;
import com.gaea.doe.pojo.DoeInstanceConnect;
import org.springframework.data.domain.Page;

import java.util.List;

/**
 * ReviewService
 * <p>
 *
 * @author LRR
 * @since 2025/2/25
 */
public interface ReviewService {
    ResponseResult startReview(String recordSig, String userId);

    ResponseResult stopReview(String recordSig);

    List<DoeInstanceConnect> getReviewStatus(String reviewId);

    Page<Review> getReviewList(Integer pageNum, Integer pageSize, Boolean isRunning,String doeInstSig);

    ResponseResult pauseReviewer(String  recordSig);


    /**
     * 重启一个运行样式
     *
     * @param  recordSig Doe运行对应的端口
     * @return ResponseResult
     */
    ResponseResult resumeReviewer(String  recordSig);

    ResponseResult getReviewPrgCtrl(String recordSig);

    ResponseResult progressReviewCtrl(SimulationCtrl reviewCtrl);

    ResponseResult getSimReviewParamCtrl(String recordSig);

    ResponseResult getSimulationReviewRange(String recordSig);
}
