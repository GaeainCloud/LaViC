package com.gaea.plugin.pojo.csplugin;

import lombok.Data;

import java.util.List;

/**
 * The type Frame.
 *
 * @Author lrr
 * @Date 2023 /3/10 23:24
 */
@Data
public class Frame {

    /**
     *
     */
    private Head head;

    /**
     *
     */
    private List<Payload> payload;

    /**
     *
     */
    private Tail tail;
}
