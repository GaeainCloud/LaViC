# LaViC_service V2.0

Backend service suite for LaViC inside `LaViC-Mono`.

## Main Modules

- `lavic_gateway`
- `lavic_user`
- `lavic_core`
- `lavic_gis`
- `lavic_check`
- `lavic_common`
- `lavic_eval`
- `lavic_aop`

## Local Build

Install the bundled Taskflow dependency first:

```bash
mvn install:install-file -Dfile=libs/taskflow-core-1.0.0-SNAPSHOT.jar \
  -DgroupId=org.taskflow -DartifactId=taskflow-core \
  -Dversion=1.0.0-SNAPSHOT -Dpackaging=jar
```

Build everything:

```bash
mvn clean package -DskipTests
```

Build a single module example:

```bash
mvn -pl lavic_gateway -am clean package -DskipTests
```

## Local Runtime

The recommended operator entry point is `../LaViCDeploy`.

- infra comes up through `LaViCDeploy/scripts/dev/up-infra.sh`
- backend host-run starts through `LaViCDeploy/scripts/dev/run-backend.sh`
- full-stack bootstrap starts through `LaViCDeploy/scripts/dev/start-all.sh`
- `docker-compose.yml` is only a narrow local helper for the gateway/user/core Dockerfiles

## Image Builds

- gateway image uses `Dockerfile.gateway`
- user image uses `Dockerfile.user`
- core image uses `Dockerfile.core`
- core image workflows consume gaeactor package artifacts built in this monorepo

## Operational Notes

- Java 11 is required for local build and host-run flows
- MongoDB, Nacos, Neo4j, and MinIO must be reachable for a full local stack
- `lavic_core` expects `serviceData` and the prepared gaeactor runtime provided by `LaViCDeploy`
