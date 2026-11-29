package com.gaea.config;


import com.mongodb.client.MongoClient;
import com.mongodb.client.MongoClients;
import com.mongodb.client.MongoCollection;
import com.mongodb.client.MongoDatabase;
import org.bson.Document;
import org.casbin.jcasbin.model.Model;
import org.casbin.jcasbin.persist.Adapter;

import java.util.List;

/**
 * The type Mongo adapter.
 */
public class MongoAdapter implements Adapter {
    private MongoClient client;
    private MongoDatabase database;
    private MongoCollection<Document> collection;

    /**
     * Instantiates a new Mongo adapter.
     *
     * @param connectionString the connection string
     * @param dbName           the db name
     * @param collectionName   the collection name
     */
    public MongoAdapter(String connectionString, String dbName, String collectionName) {
        this.client = MongoClients.create(connectionString);
        this.database = this.client.getDatabase(dbName);
        this.collection = this.database.getCollection(collectionName);
    }

    @Override
    public void loadPolicy(Model model) {
        for (Document doc : this.collection.find()) {
            String ptype = doc.getString("ptype");
            if (ptype == null) {
                continue;
            }
            
            List<String> rule = new java.util.ArrayList<>();
            int i = 1;
            while (doc.containsKey("v" + i)) {
                rule.add(doc.getString("v" + i));
                i++;
            }
            
            if (!rule.isEmpty() && ptype != null && ptype.length() > 0) {
                String sec = ptype.substring(0, 1); // Extract section ("p" or "g") from ptype
                // Directly add to model's internal structure, similar to MongoAdapter2
                model.model.get(sec).get(ptype).policy.add(rule);
            }
        }
    }

    @Override
    public void savePolicy(Model model) {
        // Clear existing policies
        this.collection.deleteMany(new Document());
        
        // Save all policies by iterating through model's internal structure
        model.model.values().forEach(section -> 
            section.values().forEach(policyDef -> {
                String ptype = policyDef.key;
                for (List<String> rule : policyDef.policy) {
                    if (!rule.isEmpty()) {
                        addPolicy("", ptype, rule);
                    }
                }
            })
        );
    }

    @Override
    public void addPolicy(String sec, String ptype, List<String> rule) {
        Document doc = new Document("ptype", ptype);
        for (int i = 0; i < rule.size(); i++) {
            doc.append("v" + (i + 1), rule.get(i));
        }
        this.collection.insertOne(doc);
    }

    @Override
    public void removePolicy(String sec, String ptype, List<String> rule) {
        Document doc = new Document("ptype", ptype);
        for (int i = 0; i < rule.size(); i++) {
            doc.append("v" + (i + 1), rule.get(i));
        }
        this.collection.deleteOne(doc);
    }

    @Override
    public void removeFilteredPolicy(String sec, String ptype, int fieldIndex, String... fieldValues) {
        Document doc = new Document("ptype", ptype);
        for (int i = 0; i < fieldValues.length; i++) {
            doc.append("v" + (fieldIndex + i + 1), fieldValues[i]);
        }
        this.collection.deleteMany(doc);
    }

    /**
     * Close the MongoDB client connection.
     * Call this method when the adapter is no longer needed.
     */
    public void close() {
        if (this.client != null) {
            this.client.close();
        }
    }
}
