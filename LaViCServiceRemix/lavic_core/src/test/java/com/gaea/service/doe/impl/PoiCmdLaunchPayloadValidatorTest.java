package com.gaea.service.doe.impl;

import org.junit.jupiter.api.Test;

import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

class PoiCmdLaunchPayloadValidatorTest {

    @Test
    void acceptsTargetOnlyLaunchForHubRuntimeLocationCompletion() {
        String json = command("{\"targetId\":\"233916261297672230\"}");

        assertNull(PoiCmdLaunchPayloadValidator.validate(json));
    }

    @Test
    void acceptsExplicitFiveElementLocation() {
        String json = command("{\"Location\":[\"119.35\",\"25.55\",\"1000\",\"1\",\"12.5\"],\"targetId\":\"\"}");

        assertNull(PoiCmdLaunchPayloadValidator.validate(json));
    }

    @Test
    void rejectsLaunchWithoutTargetOrLocation() {
        String error = PoiCmdLaunchPayloadValidator.validate(command("{\"targetId\":\"\"}"));

        assertTrue(error.contains("有效目标实例或五元目标位置"));
    }

    @Test
    void rejectsMalformedLocationWithoutTarget() {
        String error = PoiCmdLaunchPayloadValidator.validate(
                command("{\"Location\":[\"119.35\",\"25.55\",\"1000\"],\"targetId\":\"\"}"));

        assertTrue(error.contains("有效目标实例或五元目标位置"));
    }

    @Test
    void leavesNonLaunchActionsUnchanged() {
        String json = "{\"agentId\":\"1\",\"parameters\":[{\"axnKeyword\":\"move\",\"axnVars\":[\"{}\"]}]}";

        assertNull(PoiCmdLaunchPayloadValidator.validate(json));
    }

    private static String command(String variables) {
        String escapedVariables = variables.replace("\\", "\\\\").replace("\"", "\\\"");
        return "{\"agentId\":\"233927099560874007\",\"parameters\":[{\"axnKeyword\":\"wTWpSCUl\",\"axnVars\":[\""
                + escapedVariables + "\"]}]}";
    }
}
