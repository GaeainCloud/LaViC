package com.gaea.controller.eval;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.eval.pojo.EvaluateEdge;
import com.gaea.service.eval.EvalEdgeService;
import io.swagger.annotations.Api;
import io.swagger.annotations.ApiOperation;
import io.swagger.annotations.ApiParam;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.stereotype.Controller;
import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.RequestBody;
import org.springframework.web.bind.annotation.RequestParam;
import org.springframework.web.bind.annotation.RestController;

/**
 * EvalEdgeController
 * <p>
 *
 * @author LRR
 * @since 2025/3/25
 */
@RestController
@Controller("EvalEdge")
@Api(description = "连接评估节点与节点之间的边", tags = "连接评估节点与节点之间的边")
public class EvalEdgeController {
    @Autowired
    private EvalEdgeService evalEdgeService;


    /**
     * 保存边
     * @param evaluateEdge
     * @return
     */
    @PostMapping("saveEdge")
    @ApiOperation("保存边")
    public ResponseResult saveEdge(@RequestBody @ApiParam EvaluateEdge evaluateEdge){
        evaluateEdge = evalEdgeService.saveEdge(evaluateEdge);
        return ResponseResult.success(evaluateEdge);
    }

    /**
     * 修改边
     * @param evaluateEdge
     * @return
     */
    @PostMapping("updateEdge")
    @ApiOperation("修改边")
    public ResponseResult updateEdge(@RequestBody @ApiParam EvaluateEdge evaluateEdge){
        evaluateEdge = evalEdgeService.saveEdge(evaluateEdge);
        return ResponseResult.success(evaluateEdge);
    }


    /**
     * 删除边
     * @param edgeSig
     * @return
     */
    @PostMapping("deleteEdge")
    @ApiOperation("删除边")
    public ResponseResult deleteEdge(@RequestParam @ApiParam String  edgeSig){
        boolean flag = evalEdgeService.deleteEdge(edgeSig);
        if(!flag){
            return ResponseResult.warn("删除失败");
        }
        return ResponseResult.success("删除成功");
    }

}
