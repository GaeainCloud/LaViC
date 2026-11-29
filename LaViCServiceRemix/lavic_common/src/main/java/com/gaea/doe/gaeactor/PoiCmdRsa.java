package com.gaea.doe.gaeactor;

import lombok.AllArgsConstructor;
import lombok.Data;

@Data
@AllArgsConstructor
public class PoiCmdRsa {

    private String payload;

    private String keyPath;

    private String padding;
}
