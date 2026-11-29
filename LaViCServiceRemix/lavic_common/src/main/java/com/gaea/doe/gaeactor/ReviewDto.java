package com.gaea.doe.gaeactor;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;

/**
 * ReviewDto
 * <p>
 *
 * @author LRR
 * @since 2025/2/25
 */
@Data
@AllArgsConstructor
@NoArgsConstructor
public class ReviewDto {

    private String reviewdata;

    private String operate = "review";

}
