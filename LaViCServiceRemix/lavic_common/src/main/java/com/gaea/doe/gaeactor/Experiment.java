package com.gaea.doe.gaeactor;

import lombok.Data;

@Data

public class Experiment {
    private String doeConfigSig;
    private String doeInstSignature;
    private String operate = "appendToRun";

    public Experiment(String doeConfigSig, String doeInstSignature) {
        this.doeConfigSig = doeConfigSig;
        this.doeInstSignature = doeInstSignature;
    }
}
