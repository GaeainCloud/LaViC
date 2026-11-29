import { flushPromises, mount } from '@vue/test-utils';
import { defineComponent } from 'vue';
import { message } from 'ant-design-vue';
import { beforeEach, describe, expect, it, vi } from 'vitest';
import ElevationAssets from '../ElevationAssets.vue';
import {
  findUserByTenant,
  getAllElevationAsset,
  saveElevationAsset
} from '../../../utils/cesium.js';

vi.mock('../../../utils/cesium.js', () => ({
  deleteElevationAssetById: vi.fn(),
  findUserByTenant: vi.fn(),
  getAllElevationAsset: vi.fn(),
  getElevationAssetById: vi.fn(),
  saveElevationAsset: vi.fn(),
  updateElevationAsset: vi.fn()
}));

vi.mock('ant-design-vue', () => ({
  message: {
    error: vi.fn(),
    info: vi.fn(),
    success: vi.fn(),
    warning: vi.fn()
  }
}));

const emptyPage = { code: 200, data: { content: [], totalElements: 0 } };
const KeepAliveHost = defineComponent({
  name: 'KeepAliveHost',
  components: { ElevationAssets },
  template: `
    <Transition name="route-fade" appear>
      <KeepAlive>
        <ElevationAssets />
      </KeepAlive>
    </Transition>
  `
});

describe('ElevationAssets', () => {
  beforeEach(() => {
    vi.clearAllMocks();
    sessionStorage.clear();
    findUserByTenant.mockResolvedValue({ code: 200, data: [] });
    getAllElevationAsset.mockResolvedValue(emptyPage);
  });

  it('renders only the canonical server list after upload refresh', async () => {
    let resolveRefresh;
    const refreshResponse = new Promise(resolve => { resolveRefresh = resolve; });
    getAllElevationAsset
      .mockResolvedValueOnce(emptyPage)
      .mockReturnValueOnce(refreshResponse);
    saveElevationAsset.mockResolvedValue({
      code: 200,
      data: {
        elevationSig: 'elevation-new',
        assetName: 'N31E118',
        fileName: 'N31E118.hgt',
        status: 'PROCESSING'
      }
    });

    const updateError = vi.fn();
    const wrapper = mount(KeepAliveHost, {
      attachTo: document.body,
      global: {
        config: { errorHandler: updateError },
        stubs: {
          ElevationRegionMap: true,
          HgtFilePreview: true,
          'a-drawer': true,
          'a-empty': true
        }
      }
    });
    await flushPromises();
    const assetListElement = wrapper.get('[data-testid="elevation-asset-list"]').element;
    expect(wrapper.get('[data-testid="elevation-asset-list"]').findAll('article')).toHaveLength(0);

    const file = new File([new Uint8Array(1201 * 1201 * 2)], 'N31E118.hgt', {
      type: 'application/octet-stream'
    });
    const input = wrapper.get('input[type="file"]');
    Object.defineProperty(input.element, 'files', { configurable: true, value: [file] });
    await input.trigger('change');

    const uploadButton = wrapper.findAll('button').find(button => button.text().trim() === '上传');
    expect(uploadButton).toBeTruthy();
    await uploadButton.trigger('click');
    await flushPromises();

    expect(saveElevationAsset).toHaveBeenCalledOnce();
    expect(getAllElevationAsset).toHaveBeenCalledTimes(2);
    expect(wrapper.get('[data-testid="elevation-asset-list"]').element).toBe(assetListElement);
    expect(wrapper.get('[data-testid="elevation-asset-list"]').findAll('article')).toHaveLength(0);
    expect(updateError).not.toHaveBeenCalled();

    resolveRefresh({
      code: 200,
      data: {
        content: [{
          elevationSig: 'elevation-new',
          assetName: 'N31E118',
          fileName: 'N31E118.hgt',
          status: 'READY'
        }],
        totalElements: 1
      }
    });
    await flushPromises();

    expect(wrapper.get('[data-testid="elevation-asset-list"]').element).toBe(assetListElement);
    expect(wrapper.get('[data-testid="elevation-asset-list"]').findAll('article')).toHaveLength(1);
    expect(wrapper.text()).toContain('N31E118');
    expect(wrapper.text()).toContain('可用');
    expect(message.success).toHaveBeenCalledWith('HGT 文件上传成功，列表已刷新');
    expect(updateError).not.toHaveBeenCalled();
    wrapper.unmount();
  });
});
