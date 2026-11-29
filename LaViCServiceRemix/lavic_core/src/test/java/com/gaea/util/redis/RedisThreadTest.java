package com.gaea.util.redis;

import com.fasterxml.jackson.databind.ObjectMapper;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Test;

public class RedisThreadTest {

    @Test
    public void parseOodaHashKeyHandlesDecoratedRuntimeKey() {
        String key = "[ooda_/tgtfsn_id_233169447719174208_17942975761618401982/233169447719174202]_[node2-Default-string]-[sr_233929737470595074]";

        String[] endpoints = RedisThread.parseOodaHashKey(key);

        Assertions.assertArrayEquals(
                new String[]{"tgtfsn_id_233169447719174208_17942975761618401982", "233169447719174202"},
                endpoints
        );
    }

    @Test
    public void parseOodaHashKeyHandlesPlainKey() {
        String[] endpoints = RedisThread.parseOodaHashKey("ooda_/src/dst");

        Assertions.assertArrayEquals(new String[]{"src", "dst"}, endpoints);
    }

    @Test
    public void isInactiveOodaDataTreatsRemoveAsInactive() throws Exception {
        String message = "{\"ooda_status\":\"remove\",\"ooda_type\":\"o1_senseby\"}";

        Assertions.assertTrue(RedisThread.isInactiveOodaData(message, new ObjectMapper()));
    }
}
