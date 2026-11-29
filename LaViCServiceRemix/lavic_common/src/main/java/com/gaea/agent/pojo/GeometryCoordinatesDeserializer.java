package com.gaea.agent.pojo;

import com.fasterxml.jackson.core.JsonParser;
import com.fasterxml.jackson.core.type.TypeReference;
import com.fasterxml.jackson.databind.DeserializationContext;
import com.fasterxml.jackson.databind.JsonDeserializer;
import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;

import java.io.IOException;
import java.util.ArrayList;
import java.util.List;

public class GeometryCoordinatesDeserializer extends JsonDeserializer<List<List<List<List<Double>>>>> {
    @Override
    public List<List<List<List<Double>>>> deserialize(JsonParser p, DeserializationContext ctxt) throws IOException {
        ObjectMapper mapper = (ObjectMapper) p.getCodec();
        JsonNode node = mapper.readTree(p);
        if (node == null || !node.isArray()) {
            return null;
        }
        if (node.size() == 0) {
            return new ArrayList<>();
        }
        JsonNode first = node.get(0);
        if (first == null || !first.isArray()) {
            return null;
        }
        JsonNode second = first.size() > 0 ? first.get(0) : null;
        if (second == null || !second.isArray()) {
            return null;
        }
        JsonNode third = second.size() > 0 ? second.get(0) : null;
        if (third != null && third.isNumber()) {
            List<List<List<Double>>> polygon = mapper.convertValue(node, new TypeReference<List<List<List<Double>>>>() {});
            List<List<List<List<Double>>>> wrapped = new ArrayList<>();
            wrapped.add(polygon);
            return wrapped;
        }
        return mapper.convertValue(node, new TypeReference<List<List<List<List<Double>>>>>() {});
    }
}
