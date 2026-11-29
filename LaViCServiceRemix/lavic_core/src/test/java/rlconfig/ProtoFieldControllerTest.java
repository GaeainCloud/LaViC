package rlconfig;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.controller.rlconfig.ProtoFieldController;
import com.gaea.rlconfig.pojo.ProtoField;
import com.gaea.service.rlconfig.ProtoFieldService;
import org.junit.Assert;
import org.junit.Test;

import java.lang.reflect.Field;

public class ProtoFieldControllerTest {

    @Test
    public void getAllProtoField() throws Exception {
        StubProtoFieldService stub = new StubProtoFieldService();
        ProtoFieldController controller = createController(stub);

        ResponseResult result = controller.getAllProtoField("protoA", "fieldB", "1", "10");

        Assert.assertNotNull(result);
        Assert.assertEquals("protoA", stub.protoName);
        Assert.assertEquals("fieldB", stub.fieldName);
        Assert.assertEquals("1", stub.pageNum);
        Assert.assertEquals("10", stub.pageSize);
        Assert.assertEquals(Integer.valueOf(200), result.getCode());
    }

    @Test
    public void getProtoFieldById() throws Exception {
        StubProtoFieldService stub = new StubProtoFieldService();
        ProtoFieldController controller = createController(stub);

        ResponseResult result = controller.getProtoFieldById("field_123");

        Assert.assertNotNull(result);
        Assert.assertEquals("field_123", stub.fieldSig);
        Assert.assertEquals(Integer.valueOf(200), result.getCode());
    }

    @Test
    public void saveField() throws Exception {
        StubProtoFieldService stub = new StubProtoFieldService();
        ProtoFieldController controller = createController(stub);

        ProtoField protoField = new ProtoField();
        protoField.setProto("protoA");
        protoField.setField("fieldA");
        protoField.setFieldType("string");

        ResponseResult result = controller.saveField(protoField);

        Assert.assertNotNull(result);
        Assert.assertEquals(1, stub.saveCalls);
        Assert.assertEquals(protoField, stub.lastProtoField);
        Assert.assertEquals(Integer.valueOf(200), result.getCode());
    }

    @Test
    public void updateField() throws Exception {
        StubProtoFieldService stub = new StubProtoFieldService();
        ProtoFieldController controller = createController(stub);

        ProtoField protoField = new ProtoField();
        protoField.setProto("protoB");
        protoField.setField("fieldB");
        protoField.setFieldType("int");

        ResponseResult result = controller.updateField(protoField);

        Assert.assertNotNull(result);
        Assert.assertEquals(1, stub.updateCalls);
        Assert.assertEquals(protoField, stub.lastProtoField);
        Assert.assertEquals(Integer.valueOf(200), result.getCode());
    }

    private static ProtoFieldController createController(StubProtoFieldService stub) throws Exception {
        ProtoFieldController controller = new ProtoFieldController();
        inject(controller, "protoFieldService", stub);
        return controller;
    }

    private static void inject(Object target, String fieldName, Object value) throws Exception {
        Field field = target.getClass().getDeclaredField(fieldName);
        field.setAccessible(true);
        field.set(target, value);
    }

    static class StubProtoFieldService implements ProtoFieldService {
        String protoName;
        String fieldName;
        String pageNum;
        String pageSize;
        String fieldSig;
        ProtoField lastProtoField;
        int saveCalls;
        int updateCalls;

        @Override
        public ResponseResult getAllProtoField(String protoName, String fieldName, String pageNum, String pageSize) {
            this.protoName = protoName;
            this.fieldName = fieldName;
            this.pageNum = pageNum;
            this.pageSize = pageSize;
            return ResponseResult.success("ok", "getAll");
        }

        @Override
        public ResponseResult getProtoFieldById(String fieldSig) {
            this.fieldSig = fieldSig;
            return ResponseResult.success("ok", fieldSig);
        }

        @Override
        public ResponseResult saveField(ProtoField protoField) {
            this.lastProtoField = protoField;
            this.saveCalls++;
            return ResponseResult.success("ok", protoField);
        }

        @Override
        public ResponseResult updateField(ProtoField protoField) {
            this.lastProtoField = protoField;
            this.updateCalls++;
            return ResponseResult.success("ok", protoField);
        }
    }
}
