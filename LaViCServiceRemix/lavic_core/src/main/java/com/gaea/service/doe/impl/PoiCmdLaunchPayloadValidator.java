package com.gaea.service.doe.impl;

import com.google.gson.JsonArray;
import com.google.gson.JsonElement;
import com.google.gson.JsonObject;
import com.google.gson.JsonParser;

/**
 * Rejects structurally unsafe legacy launch commands before they reach the
 * native engine. A target-only command remains valid because the Hub resolves
 * its current runtime location authoritatively.
 */
final class PoiCmdLaunchPayloadValidator {
    private static final String LEGACY_LAUNCH_KEYWORD = "wTWpSCUl";

    private PoiCmdLaunchPayloadValidator() {
    }

    static String validate(String commandJson) {
        final JsonObject command;
        try {
            command = JsonParser.parseString(commandJson).getAsJsonObject();
        } catch (RuntimeException exception) {
            return "动作指令格式无效，已拒绝转发";
        }

        JsonArray parameters = command.has("parameters") && command.get("parameters").isJsonArray()
                ? command.getAsJsonArray("parameters")
                : new JsonArray();
        for (JsonElement parameterElement : parameters) {
            if (!parameterElement.isJsonObject()) {
                continue;
            }
            JsonObject parameter = parameterElement.getAsJsonObject();
            if (!LEGACY_LAUNCH_KEYWORD.equals(asString(parameter.get("axnKeyword")))) {
                continue;
            }

            JsonObject variables = mergeVariables(parameter.get("axnVars"));
            if (hasValidTargetId(variables.get("targetId")) || hasValidLocation(variables.get("Location"))) {
                continue;
            }
            return "发射指令必须包含有效目标实例或五元目标位置，已拒绝转发以保护仿真进程";
        }
        return null;
    }

    private static JsonObject mergeVariables(JsonElement axnVarsElement) {
        JsonObject merged = new JsonObject();
        if (axnVarsElement == null || !axnVarsElement.isJsonArray()) {
            return merged;
        }
        for (JsonElement item : axnVarsElement.getAsJsonArray()) {
            JsonElement parsed = item;
            if (item.isJsonPrimitive() && item.getAsJsonPrimitive().isString()) {
                try {
                    parsed = JsonParser.parseString(item.getAsString());
                } catch (RuntimeException ignored) {
                    continue;
                }
            }
            if (!parsed.isJsonObject()) {
                continue;
            }
            for (String key : parsed.getAsJsonObject().keySet()) {
                merged.add(key, parsed.getAsJsonObject().get(key));
            }
        }
        return merged;
    }

    private static boolean hasValidTargetId(JsonElement value) {
        String targetId = asString(value).trim();
        if (targetId.isEmpty()) {
            return false;
        }
        for (int index = 0; index < targetId.length(); index++) {
            if (!Character.isDigit(targetId.charAt(index))) {
                return false;
            }
        }
        return !"0".equals(targetId);
    }

    private static boolean hasValidLocation(JsonElement value) {
        if (value == null || !value.isJsonArray()) {
            return false;
        }
        JsonArray location = value.getAsJsonArray();
        if (location.size() != 5) {
            return false;
        }
        Double longitude = asFiniteNumber(location.get(0));
        Double latitude = asFiniteNumber(location.get(1));
        Double height = asFiniteNumber(location.get(2));
        Double reference = asFiniteNumber(location.get(3));
        Double timestamp = asFiniteNumber(location.get(4));
        return longitude != null && longitude >= -180.0 && longitude <= 180.0
                && latitude != null && latitude >= -90.0 && latitude <= 90.0
                && !(longitude == 0.0 && latitude == 0.0)
                && height != null && reference != null && timestamp != null;
    }

    private static Double asFiniteNumber(JsonElement value) {
        if (value == null || value.isJsonNull() || !value.isJsonPrimitive()) {
            return null;
        }
        try {
            double parsed = Double.parseDouble(value.getAsString());
            return Double.isFinite(parsed) ? parsed : null;
        } catch (NumberFormatException exception) {
            return null;
        }
    }

    private static String asString(JsonElement value) {
        return value != null && !value.isJsonNull() && value.isJsonPrimitive()
                ? value.getAsString()
                : "";
    }
}
