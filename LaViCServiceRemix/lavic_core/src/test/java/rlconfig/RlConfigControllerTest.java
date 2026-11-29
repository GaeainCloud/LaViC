package rlconfig;

import com.gaea.cmo.util.ResponseResult;
import com.gaea.controller.rlconfig.RlConfigController;
import com.gaea.rlconfig.pojo.RlConfig;
import com.gaea.service.rlconfig.RlConfigService;
import org.junit.Assert;
import org.junit.Test;

import java.lang.reflect.Field;

public class RlConfigControllerTest {

    @Test
    public void getAllRlConfig() throws Exception {
        StubRlConfigService stub = new StubRlConfigService();
        RlConfigController controller = createController(stub);

        ResponseResult result = controller.getAllRlConfig(
                "user_1",
                "configA",
                "2026-01-01",
                ",",
                1,
                "1",
                "10"
        );

        Assert.assertNotNull(result);
        Assert.assertEquals("user_1", stub.userId);
        Assert.assertEquals("configA", stub.configName);
        Assert.assertEquals("2026-01-01", stub.order);
        Assert.assertEquals("1", stub.status);
        Assert.assertEquals("1", stub.pageNum);
        Assert.assertEquals("10", stub.pageSize);
        Assert.assertEquals(Integer.valueOf(200), result.getCode());
    }

    @Test
    public void getRlConfigCount() throws Exception {
        StubRlConfigService stub = new StubRlConfigService();
        RlConfigController controller = createController(stub);

        ResponseResult result = controller.getRlConfigCount("");

        Assert.assertNotNull(result);
        Assert.assertEquals(1, stub.getCountCalls);
        Assert.assertEquals(Integer.valueOf(200), result.getCode());
    }

    @Test
    public void getRlConfigById() throws Exception {
        StubRlConfigService stub = new StubRlConfigService();
        RlConfigController controller = createController(stub);

        ResponseResult result = controller.getRlConfigById("rl_123");

        Assert.assertNotNull(result);
        Assert.assertEquals("rl_123", stub.configSig);
        Assert.assertEquals(Integer.valueOf(200), result.getCode());
    }

    @Test
    public void saveRlConfig() throws Exception {
        StubRlConfigService stub = new StubRlConfigService();
        RlConfigController controller = createController(stub);

        RlConfig rlConfig = new RlConfig();
        rlConfig.setRlConfigName("configA");
        rlConfig.setAlgorithmName("PPO");

        ResponseResult result = controller.saveRlConfig(rlConfig, "user_2");

        Assert.assertNotNull(result);
        Assert.assertEquals("user_2", stub.userId);
        Assert.assertEquals(1, stub.saveCalls);
        Assert.assertEquals(rlConfig, stub.lastConfig);
        Assert.assertEquals(Integer.valueOf(200), result.getCode());
    }

    @Test
    public void updateRlConfig() throws Exception {
        StubRlConfigService stub = new StubRlConfigService();
        RlConfigController controller = createController(stub);

        RlConfig rlConfig = new RlConfig();
        rlConfig.setRlConfigName("configB");
        rlConfig.setAlgorithmName("PPO");

        ResponseResult result = controller.updateRlConfig(rlConfig, "user_3");

        Assert.assertNotNull(result);
        Assert.assertEquals("user_3", stub.userId);
        Assert.assertEquals(1, stub.updateCalls);
        Assert.assertEquals(rlConfig, stub.lastConfig);
        Assert.assertEquals(Integer.valueOf(200), result.getCode());
    }

    @Test
    public void deleteRlConfig() throws Exception {
        StubRlConfigService stub = new StubRlConfigService();
        RlConfigController controller = createController(stub);

        ResponseResult result = controller.deleteRlConfig("rl_999");

        Assert.assertNotNull(result);
        Assert.assertEquals("rl_999", stub.configSig);
        Assert.assertEquals(1, stub.deleteCalls);
        Assert.assertEquals(Integer.valueOf(200), result.getCode());
    }

    @Test
    public void runRlConfig() throws Exception {
        StubRlConfigService stub = new StubRlConfigService();
        RlConfigController controller = createController(stub);

        ResponseResult result = controller.runRlConfig("","rl_888");

        Assert.assertNotNull(result);
        Assert.assertEquals("rl_888", stub.configSig);
        Assert.assertEquals(1, stub.runCalls);
        Assert.assertEquals(Integer.valueOf(200), result.getCode());
    }

    private static RlConfigController createController(StubRlConfigService stub) throws Exception {
        RlConfigController controller = new RlConfigController();
        inject(controller, "rlConfigService", stub);
        return controller;
    }

    private static void inject(Object target, String fieldName, Object value) throws Exception {
        Field field = target.getClass().getDeclaredField(fieldName);
        field.setAccessible(true);
        field.set(target, value);
    }

    static class StubRlConfigService implements RlConfigService {
        String userId;
        String configName;
        String order;
        String modelUrl;
        Integer status;
        String pageNum;
        String pageSize;
        String configSig;
        RlConfig lastConfig;
        int saveCalls;
        int updateCalls;
        int deleteCalls;
        int runCalls;
        int getCountCalls;

        @Override
        public ResponseResult getAllRlConfig(String userId, String configName, String order,String modelUrl, Integer status, String pageNum, String pageSize) {
            this.userId = userId;
            this.configName = configName;
            this.order = order;
            this.modelUrl = modelUrl;
            this.status = status;
            this.pageNum = pageNum;
            this.pageSize = pageSize;
            return ResponseResult.success("ok", "getAll");
        }

        @Override
        public ResponseResult getRlConfigCount(String userId) {
            return null;
        }


        @Override
        public ResponseResult getRlConfigById(String configSig) {
            this.configSig = configSig;
            return ResponseResult.success("ok", configSig);
        }

        @Override
        public ResponseResult saveRlConfig(RlConfig rlConfig, String userId) {
            this.lastConfig = rlConfig;
            this.userId = userId;
            this.saveCalls++;
            return ResponseResult.success("ok", rlConfig);
        }

        @Override
        public ResponseResult updateRlConfig(RlConfig rlConfig, String userId) {
            this.lastConfig = rlConfig;
            this.userId = userId;
            this.updateCalls++;
            return ResponseResult.success("ok", rlConfig);
        }

        @Override
        public ResponseResult deleteRlConfig(String configSig) {
            this.configSig = configSig;
            this.deleteCalls++;
            return ResponseResult.success("ok", configSig);
        }

        @Override
        public ResponseResult runRlConfig(String token,String configSig) {
            this.configSig = configSig;
            this.runCalls++;
            return ResponseResult.success("ok", configSig);
        }

        @Override
        public ResponseResult stopRlConfig(String configSig) {

            return null;
        }
    }
}
