package com.gaea.doe.gaeactor;

import lombok.Data;

import java.util.List;

/**
 * GaeactorFormationDto
 * <p>
 * @author LRR
 * @since 2026/1/4
 */
@Data
public class GaeactorFormationDto {

    private List<FormationSig> formationsigs;
    private String recordSig;
}

class FormationSig {
    private String formationqueryinfo;
    private String formationquerytype;
}
