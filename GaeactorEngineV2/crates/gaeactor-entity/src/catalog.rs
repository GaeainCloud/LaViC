use std::collections::BTreeMap;

use serde::{Deserialize, Serialize};

use crate::EntityRecord;

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct EntityCatalog {
    pub entities: Vec<EntityRecord>,
}

impl EntityCatalog {
    pub fn count(&self) -> usize {
        self.entities.len()
    }

    pub fn replace_all(&mut self, entities: Vec<EntityRecord>) {
        self.entities = entities;
    }

    pub fn upsert(&mut self, entity: EntityRecord) {
        if let Some(existing) = self
            .entities
            .iter_mut()
            .find(|candidate| candidate.entity_id == entity.entity_id)
        {
            *existing = entity;
        } else {
            self.entities.push(entity);
        }
    }

    pub fn get(&self, entity_id: &str) -> Option<&EntityRecord> {
        self.entities
            .iter()
            .find(|entity| entity.entity_id == entity_id)
    }

    pub fn ids(&self) -> Vec<String> {
        self.entities
            .iter()
            .map(|entity| entity.entity_id.clone())
            .collect()
    }

    pub fn by_kind(&self) -> BTreeMap<String, usize> {
        let mut counts = BTreeMap::new();
        for entity in &self.entities {
            *counts.entry(entity.entity_kind.clone()).or_insert(0) += 1;
        }
        counts
    }
}
