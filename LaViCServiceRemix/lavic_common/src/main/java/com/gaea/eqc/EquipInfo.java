package com.gaea.eqc;

import com.gaea.eqc.pojo.EquipType;
import com.gaea.eqc.pojo.EquipUsage;
import com.gaea.eqc.pojo.InstallPosition;
import lombok.Data;

import java.util.List;

/**
 * The type Equip info.
 */
@Data
public class EquipInfo {
    private List<EquipType> equipTypes;
    private List<InstallPosition> installPositions;
    private List<EquipUsage> equipUsages;

}
