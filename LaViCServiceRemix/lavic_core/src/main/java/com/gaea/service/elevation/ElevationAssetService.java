package com.gaea.service.elevation;

import com.gaea.elevation.pojo.ElevationAsset;
import org.springframework.data.domain.Page;
import org.springframework.web.multipart.MultipartFile;

import java.io.IOException;

public interface ElevationAssetService {
    ElevationAsset saveElevationAsset(MultipartFile file, String userId) throws IOException;
    ElevationAsset updateElevationAsset(ElevationAsset asset, String userId);
    boolean deleteElevationAsset(String elevationSig, String userId) throws IOException;
    ElevationAsset getElevationAssetById(String elevationSig, String userId);
    Page<ElevationAsset> selectAllElevationAsset(String pageNum, String pageSize, String assetName,
                                                  String createdById, String userId);
    boolean isAccess(ElevationAsset asset, String userId);
}
