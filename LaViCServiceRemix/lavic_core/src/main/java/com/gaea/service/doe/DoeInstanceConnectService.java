package com.gaea.service.doe;

import com.gaea.doe.pojo.DoeInstanceConnect;

import java.util.List;

/**
 * DoeInstanceConnectService
 * <p>
 *
 * @Description: TODO
 * @author：LRR
 * @date：2025/2/11
 */
public interface DoeInstanceConnectService {
    DoeInstanceConnect saveConnect(DoeInstanceConnect connect);

    void removeBySim(String simulationSig,String recordSig);

    List<DoeInstanceConnect> getConnectBySim(String simulationSig,String recordSig);

    DoeInstanceConnect getConnectByReview(String reviewId);

    List<String> getRunningReview();

    List<DoeInstanceConnect> removeConnectByReview(String reviewId);

    List<DoeInstanceConnect> getAllConnect();

    DoeInstanceConnect getConnectById(String recordSig);


}
