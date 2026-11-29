#!/usr/bin/env bash
set -euo pipefail
set +x

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
ENV_FILE="${PROJECT_DIR}/.env"

if [[ ! -f "${ENV_FILE}" ]]; then
  echo "Missing ${ENV_FILE}. Complete the deployment setup first." >&2
  exit 1
fi

run_bootstrap() {
  local action="$1"
  {
    printf 'const action = "%s";\n' "${action}"
    printf 'const tenantName = Buffer.from("%s", "base64").toString("utf8");\n' "${tenant_name_base64:-}"
    printf 'const username = Buffer.from("%s", "base64").toString("utf8");\n' "${username_base64:-}"
    printf 'const passwordHash = "%s";\n' "${password_hash:-}"
    cat <<'MONGO_SCRIPT'
const app = new Mongo("mongodb://127.0.0.1:27017/?directConnection=true").getDB("lavic");
app.auth(process.env.MONGO_APP_USERNAME, process.env.MONGO_APP_PASSWORD);
const tenants = app.getCollection("Tenant");
const users = app.getCollection("LoginUser");
const tenantId = "000001";

function initialize() {
  const existingTenants = tenants.find({}).limit(2).toArray();
  let [tenant] = existingTenants;

  // A pending marker makes a tenant-only write recoverable on standalone MongoDB.
  const pending = existingTenants.length === 1 && tenant._id === tenantId &&
    tenant.localAccountSetup?.userId && tenant.localAccountSetup?.username;
  if (users.findOne({}, { _id: 1 }) || (tenant && !pending)) {
    print("Existing application data found. Initialization skipped.");
    return;
  }

  // Core can seed the default camp after its port accepts connections.
  const deadline = Date.now() + 60_000;
  let observers;
  do {
    observers = app.getCollection("Camp")
      .find({ campName: "导调方", isLeader: true }, { _id: 1 }).limit(2).toArray();
    if (action !== "inspect" || observers.length !== 0 || Date.now() >= deadline) {
      break;
    }
    sleep(1000);
  } while (true);
  if (observers.length !== 1) {
    throw new Error("The deployment must have exactly one 导调方 camp. Check lavic-core startup before running initialization.");
  }

  const state = pending ? "resume" : "new";
  if (action === "inspect") {
    print(state);
    return;
  }
  if (action !== state) {
    throw new Error("Initialization state changed. Run this command again.");
  }

  if (!tenant) {
    const { randomInt } = require("node:crypto");
    const userId = String(Date.now()) + String(randomInt(100000)).padStart(5, "0");
    tenant = {
      _id: tenantId,
      tenantName,
      isEnable: true,
      delete: false,
      doeMaxRunNum: 1,
      localAccountSetup: { userId, username }
    };
    tenants.insertOne(tenant);
  }

  const setup = tenant.localAccountSetup;
  users.insertOne({
    _id: setup.userId,
    username: setup.username,
    name: setup.username,
    password: passwordHash,
    tenantId: [tenantId],
    camps: [observers[0]._id],
    isDel: false,
    isBuiltIn: false,
    userRoleId: [],
    systemRoleId: []
  });
  tenants.updateOne({ _id: tenantId, "localAccountSetup.userId": setup.userId }, {
    $unset: { localAccountSetup: "" }
  });

  print("Local account created. Sign in as " + setup.username + " with tenant " + tenantId + ".");
}

initialize();
MONGO_SCRIPT
  } | docker compose --env-file "${ENV_FILE}" -f "${PROJECT_DIR}/docker-compose.yml" \
    exec -T mongo mongosh --nodb --norc --quiet --file /dev/stdin
}

state="$(run_bootstrap inspect)"
case "${state}" in
  new)
    IFS= read -r -p "Initial tenant name: " tenant_name
    IFS= read -r -p "Initial username: " username
    if [[ -z "${tenant_name//[[:space:]]/}" || -z "${username//[[:space:]]/}" ]]; then
      echo "The tenant name and username are required." >&2
      exit 1
    fi
    tenant_name_base64="$(printf '%s' "${tenant_name}" | base64 -w 0)"
    username_base64="$(printf '%s' "${username}" | base64 -w 0)"
    ;;
  resume)
    echo "Resuming initialization for the tenant and username already entered."
    ;;
  'Existing application data found. Initialization skipped.')
    echo "${state}"
    exit 0
    ;;
  *)
    echo "Unable to determine application initialization state." >&2
    exit 1
    ;;
esac

IFS= read -r -s -p "Initial password: " password
printf '\n' >&2
IFS= read -r -s -p "Confirm password: " confirmation
printf '\n' >&2
if [[ -z "${password//[[:space:]]/}" || "${password}" != "${confirmation}" ]]; then
  echo "Enter a nonempty password and confirm it." >&2
  exit 1
fi

# Match the password format consumed by the current lavic-user image.
password_hash="$(printf '%s' "${password}" | md5sum)"
password_hash="${password_hash%% *}"
unset password confirmation
run_bootstrap "${state}"
