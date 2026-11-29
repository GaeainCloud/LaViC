db = db.getSiblingDB('lavic');
db.createUser({
  user: process.env.MONGO_APP_USERNAME,
  pwd: process.env.MONGO_APP_PASSWORD,
  roles: [{ role: 'readWrite', db: 'lavic' }]
});

// Core seeds built-in accounts when these collections are missing.
// Creating them here leaves first-account setup to the deployment.
db.createCollection('Tenant');
db.createCollection('LoginUser');
