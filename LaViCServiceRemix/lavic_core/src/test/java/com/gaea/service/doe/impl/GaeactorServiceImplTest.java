package com.gaea.service.doe.impl;

import org.junit.jupiter.api.Test;

import java.util.List;
import java.util.Map;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;

class GaeactorServiceImplTest {

    @Test
    void parsesRuntimeStateAsStructuredJsonInsteadOfReturningAString() throws Exception {
        Object parsed = GaeactorServiceImpl.parseJsonResponse(
                "{\"agents\":[{\"agentId\":\"agent-1\",\"speed\":23.5}]}"
        );

        Map<?, ?> root = (Map<?, ?>) parsed;
        List<?> agents = (List<?>) root.get("agents");
        Map<?, ?> agent = (Map<?, ?>) agents.get(0);
        assertEquals("agent-1", agent.get("agentId"));
        assertEquals(23.5D, agent.get("speed"));
    }

    @Test
    void rejectsEmptyRuntimeStateResponses() {
        assertThrows(IllegalArgumentException.class,
                () -> GaeactorServiceImpl.parseJsonResponse("  "));
    }
}
