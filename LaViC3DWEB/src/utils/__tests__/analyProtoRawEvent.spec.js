import { describe, expect, it } from 'vitest';
import { parseRawEventTriggerData } from '../../../public/js/analyProto.js';

const writeUint64 = (view, offset, value) => {
  view.setBigUint64(offset, BigInt(value), true);
};

describe('raw gaeactor event frames', () => {
  it('decodes a 481-byte simple event without shifting lifecycle fields', () => {
    const bytes = new Uint8Array(481);
    const view = new DataView(bytes.buffer);
    const eventInfoOffset = 8;

    view.setInt32(0, 3, true);
    view.setInt32(4, 3, true);
    writeUint64(view, eventInfoOffset, '234267188224286784');
    writeUint64(view, eventInfoOffset + 8, '234267188224286838');
    writeUint64(view, eventInfoOffset + 16, '15057308886932990366');
    view.setUint8(eventInfoOffset + 94, 0);
    view.setUint8(eventInfoOffset + 274, 9);
    view.setFloat64(eventInfoOffset + 421, 750.5, true);
    writeUint64(view, eventInfoOffset + 429, '1920199');
    view.setFloat64(eventInfoOffset + 437, 0, true);
    view.setFloat64(eventInfoOffset + 445, 897352.4, true);
    view.setFloat64(eventInfoOffset + 453, 1097352.4, true);
    view.setInt32(eventInfoOffset + 461, 12, true);
    view.setFloat64(eventInfoOffset + 465, 996352.4, true);

    const decoded = parseRawEventTriggerData(bytes);
    const wrapper = decoded.transeventlistdatasimple[0];
    const event = wrapper.event;

    expect(wrapper.eventType).toBe(3);
    expect(event.eventType).toBe(3);
    expect(event.eventifo.mSensorid).toBe('234267188224286784');
    expect(event.eventifo.mEntityid).toBe('234267188224286838');
    expect(event.eventifo.mSensingmediaid).toBe('15057308886932990366');
    expect(event.eventifo.mSensorposinfo.PARAMAttached).toBe(false);
    expect(event.eventifo.mSensorproprety.PARAMWaveUsage).toBe(9);
    expect(event.eventifo.mDistance).toBe(750.5);
    expect(event.eventifo.mTimestamp).toBe('1920199');
    expect(event.eventifo.mSensorHgtRange.PARAMWaveInfoEntropy).toBe(12);
    expect(event.eventifo.mEntityHgt).toBeCloseTo(996352.4);
  });
});
