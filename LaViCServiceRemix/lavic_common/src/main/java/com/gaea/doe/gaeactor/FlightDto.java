package com.gaea.doe.gaeactor;

import lombok.Data;

import java.util.List;

/**
 * FlightDto
 * <p>
 * @author LRR
 * @since 2026/1/4
 */
@Data
public class FlightDto {
    private String recordSig;

    private List<String> flightsId;
}
