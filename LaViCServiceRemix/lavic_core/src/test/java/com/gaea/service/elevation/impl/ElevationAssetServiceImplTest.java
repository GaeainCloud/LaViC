package com.gaea.service.elevation.impl;

import com.gaea.cmo.pojo.Audit;
import com.gaea.elevation.pojo.ElevationAsset;
import org.junit.jupiter.api.Test;

import java.util.Arrays;
import java.util.Collections;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

class ElevationAssetServiceImplTest {

    @Test
    void assetIsVisibleToOwnerOrBoundTenantOnly() {
        Audit audit = new Audit();
        audit.setCreatedById("owner");
        ElevationAsset asset = new ElevationAsset()
                .setAudit(audit)
                .setBindTenants(Collections.singletonList("tenant-a"));

        assertTrue(ElevationAssetServiceImpl.isVisibleTo(asset, "owner", Collections.emptyList()));
        assertTrue(ElevationAssetServiceImpl.isVisibleTo(asset, "reader", Arrays.asList("tenant-a", "tenant-b")));
        assertFalse(ElevationAssetServiceImpl.isVisibleTo(asset, "reader", Collections.singletonList("tenant-b")));
    }

    @Test
    void tenantBindingsAreRestrictedToCurrentUsersTenants() {
        assertEquals(Arrays.asList("tenant-b", "tenant-a"), ElevationAssetServiceImpl.allowedTenantBindings(
                Arrays.asList("tenant-b", "tenant-x", "tenant-a", "tenant-b"),
                Arrays.asList("tenant-a", "tenant-b")));
    }

    @Test
    void paginationMustBePositiveAndWithinLimit() {
        assertEquals(1, ElevationAssetServiceImpl.parsePositiveInt("1", "pageNum", Integer.MAX_VALUE));
        assertEquals(1000, ElevationAssetServiceImpl.parsePositiveInt("1000", "pageSize", 1000));
        assertThrows(IllegalArgumentException.class,
                () -> ElevationAssetServiceImpl.parsePositiveInt("0", "pageNum", Integer.MAX_VALUE));
        assertThrows(IllegalArgumentException.class,
                () -> ElevationAssetServiceImpl.parsePositiveInt("1001", "pageSize", 1000));
        assertThrows(IllegalArgumentException.class,
                () -> ElevationAssetServiceImpl.parsePositiveInt("abc", "pageSize", 1000));
    }
}
