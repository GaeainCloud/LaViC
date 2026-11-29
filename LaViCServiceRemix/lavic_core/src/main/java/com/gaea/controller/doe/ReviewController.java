package com.gaea.controller.doe;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.doe.gaeactor.Review;
import com.gaea.doe.gaeactor.SimulationCtrl;
import com.gaea.doe.pojo.DoeInstanceConnect;
import com.gaea.service.doe.ReviewService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.data.domain.Page;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.*;

import java.util.List;

/**
 * ReviewController
 * <p>
 *
 * @author LRR
 * @since 2025/2/25
 */
@RestController
@Controller("Review")
@Api(description = "回放控制", tags = "回放控制")
public class ReviewController {
    @Autowired
    private ReviewService reviewService;


    /**
     * 运行某一个想定的回放
     *
     * @param recordSig the config id65
     * @param userId   the user id
     * @return response result
     */
    @ApiOperation("启动回放")
    @GetMapping("startReview")
    public ResponseResult startReview(
            @RequestParam @ApiParam("回放Id") String recordSig,
            @RequestHeader("X-UserId") String userId) {
        ResponseResult result = reviewService.startReview(recordSig, userId);
        return result;
    }


    /**
     * 停止某一个想定的回放
     *
     * @param recordSig the config id65
     * @return response result
     */
    @ApiOperation("停止某一个想定的回放")
    @GetMapping("stopReview")
    public ResponseResult stopReview(
            @RequestParam @ApiParam("回放Id") String recordSig) {
        ResponseResult result = reviewService.stopReview(recordSig);
        return result;
    }



    /**
     * 暂停想定
     *
     * @param recordSig

     * @return
     */
    @PostMapping("pauseReviewer")
    @ApiOperation("暂停回放")
    public ResponseResult pauseReviewer(
            @RequestParam @ApiParam("记录id") String recordSig) {
        ResponseResult result = reviewService.pauseReviewer(recordSig);
        return result;
    }


    /**
     * 重启回放
     *
     * @param recordSig

     * @return
     */
    @PostMapping("resumeReviewer")
    @ApiOperation("重启回放")
    public ResponseResult resumeReviewer(
            @RequestParam @ApiParam("记录id") String recordSig) {
        ResponseResult result = reviewService.resumeReviewer(recordSig);
        return result;
    }


    /**
     * 获取回放的连接信息
     *
     * @param reviewId the simulation sig
     * @return container status
     */
    @GetMapping("getReviewStatus")
    @ApiOperation("获取回放的连接信息")
    public ResponseResult getReviewStatus(
            @RequestParam @ApiParam("回放Id") String reviewId) {
        List<DoeInstanceConnect> doeInstanceConnects = reviewService.getReviewStatus(reviewId);
        if (doeInstanceConnects == null) {
            return ResponseResult.error("回放不存在获取或者想没有运行");
        }
        return ResponseResult.success(doeInstanceConnects);
    }



    /**
     * 获取回放列表
     *
     * @return
     */
    @GetMapping("getReviewList")
    @ApiOperation("获取回放列表")
    public ResponseResult getReviewList(@RequestParam(required = true, defaultValue = "1") @ApiParam("当前页") Integer pageNum,
                                        @RequestParam(required = true, defaultValue = "10") @ApiParam("每页条数") Integer pageSize,
                                        @RequestParam(required = true) @ApiParam("是否查询运行中的回放") boolean isRunning,
                                        @RequestParam(required = true, defaultValue = "10") @ApiParam("运行Id") String doeInstSig) {
        Page<Review> Reviews = reviewService.getReviewList(pageNum, pageSize, isRunning,doeInstSig);
        return ResponseResult.success(Reviews);
    }


    /**
     * 获取回放倍速
     */
    @GetMapping("getReviewPrgCtrl")
    public ResponseResult getReviewPrgCtrl(
            @RequestParam @ApiParam("记录Id") String recordSig
    ) {
        return reviewService.getReviewPrgCtrl(recordSig);
    }


    /**
     * 修改回放启停 //修改回放进度或者速度
     */
    @PostMapping("progressReviewCtrl")
    public ResponseResult progressReviewCtrl(
            @RequestBody @ApiParam("记录Id") SimulationCtrl reviewCtrl
    ) {
        return reviewService.progressReviewCtrl(reviewCtrl);
    }


    /**
     * 获取回放状态及倍速
     */
    @GetMapping("getSimReviewParamCtrl")
    public ResponseResult getSimReviewParamCtrl(
            @RequestParam @ApiParam("记录Id") String recordSig
    ) {
        return reviewService.getSimReviewParamCtrl(recordSig);
    }


    /**
     * 获取到回放进度
     */
    @GetMapping("getSimulationReviewRange")
    public ResponseResult getSimulationReviewRange(
            @RequestParam @ApiParam("记录Id") String recordSig
    ) {
        return reviewService.getSimulationReviewRange(recordSig);
    }


}
