use serde_json::json;

use crate::{EntityCatalog, EntityRecord};

#[test]
fn catalog_upsert_replaces_existing_entity_by_id() {
    let mut catalog = EntityCatalog::default();
    catalog.upsert(EntityRecord {
        entity_id: "entity-1".to_string(),
        entity_kind: "ship".to_string(),
        payload: json!({"speed": 10}),
    });
    catalog.upsert(EntityRecord {
        entity_id: "entity-1".to_string(),
        entity_kind: "ship".to_string(),
        payload: json!({"speed": 12}),
    });

    assert_eq!(catalog.count(), 1);
    assert_eq!(
        catalog
            .get("entity-1")
            .expect("entity should exist")
            .payload["speed"],
        12
    );
}

#[test]
fn catalog_counts_entities_by_kind() {
    let mut catalog = EntityCatalog::default();
    catalog.replace_all(vec![
        EntityRecord {
            entity_id: "ship-1".to_string(),
            entity_kind: "ship".to_string(),
            payload: json!({}),
        },
        EntityRecord {
            entity_id: "ship-2".to_string(),
            entity_kind: "ship".to_string(),
            payload: json!({}),
        },
        EntityRecord {
            entity_id: "uav-1".to_string(),
            entity_kind: "uav".to_string(),
            payload: json!({}),
        },
    ]);

    assert_eq!(catalog.by_kind()["ship"], 2);
    assert_eq!(catalog.by_kind()["uav"], 1);
    assert_eq!(
        catalog.ids(),
        vec![
            "ship-1".to_string(),
            "ship-2".to_string(),
            "uav-1".to_string()
        ]
    );
}
