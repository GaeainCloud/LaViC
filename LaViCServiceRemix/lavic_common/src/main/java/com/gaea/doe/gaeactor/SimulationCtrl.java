package com.gaea.doe.gaeactor;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * reviewCtrl
 * <p>
 *
 * @author LRR
 * @since 2025/2/25
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
public class SimulationCtrl {

    private String ctrltype ="processctrl";

    private String ctrlparam;

    private String simid;

    private String recordSig = null;
}
