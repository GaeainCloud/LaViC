#!/bin/sh

set -e

CONFIG_DIR="/usr/share/nginx/html/js/config"
HTML_FILE="/usr/share/nginx/html/index.html"
TACVIEW_CONFIG_FILE="$CONFIG_DIR/tacview-runtime.js"

case "$APP_ENV" in
    local) CONFIG_SRC="$CONFIG_DIR/index.local.js" ;;
    uat) CONFIG_SRC="$CONFIG_DIR/index.uat.js" ;;
    prd) CONFIG_SRC="$CONFIG_DIR/index.prd.js" ;;
    *)   CONFIG_SRC="" ;;
esac

if [ -n "$CONFIG_SRC" ] && [ -f "$CONFIG_SRC" ]; then
    echo "Using config $CONFIG_SRC"
    cp "$CONFIG_SRC" "$CONFIG_DIR/index.js"
fi

set_window_config() {
    CONFIG_KEY="$1"
    CONFIG_VALUE="$2"
    ESCAPED_VALUE=$(printf '%s' "$CONFIG_VALUE" | sed 's/[&|]/\\&/g')

    if grep -q "^window\\.${CONFIG_KEY}[[:space:]]*=" "$CONFIG_DIR/index.js"; then
        sed -i "s|^window\\.${CONFIG_KEY}[[:space:]]*=.*|window.${CONFIG_KEY} = '${ESCAPED_VALUE}'; // injected by docker-entrypoint|" "$CONFIG_DIR/index.js"
    else
        printf "\nwindow.%s = '%s'; // injected by docker-entrypoint\n" "$CONFIG_KEY" "$CONFIG_VALUE" >> "$CONFIG_DIR/index.js"
    fi
}

if [ -n "$BASE_URL" ]; then
    echo "Updating BaseUrl to $BASE_URL"
    set_window_config "BaseUrl" "$BASE_URL"
fi

if [ -n "$WS_URL" ]; then
    echo "Updating wsUrl to $WS_URL"
    set_window_config "wsUrl" "$WS_URL"
fi

if [ -n "$REVIEW_URL" ]; then
    echo "Updating reviewUrl to $REVIEW_URL"
    set_window_config "reviewUrl" "$REVIEW_URL"
fi

if [ -n "$NEO4J_URL" ]; then
    echo "Updating neo4jUrl to $NEO4J_URL"
    set_window_config "neo4jUrl" "$NEO4J_URL"
fi

set_window_config "cesiumIonToken" "${LAVIC_WEB_CESIUM_ION_TOKEN:-}"
set_window_config "cesiumIonCommonMapToken" "${LAVIC_WEB_CESIUM_ION_COMMON_MAP_TOKEN:-}"
set_window_config "cesiumIonGeoRegionToken" "${LAVIC_WEB_CESIUM_ION_GEO_REGION_TOKEN:-}"
set_window_config "mapboxAccessToken" "${LAVIC_WEB_MAPBOX_ACCESS_TOKEN:-}"
set_window_config "mapboxOodaAccessToken" "${LAVIC_WEB_MAPBOX_OODA_ACCESS_TOKEN:-}"

if [ -n "$TACVIEW_BRIDGE_CONTROL_URL" ] || [ -n "$TACVIEW_LISTEN_ADDRESS" ] || [ -n "$TACVIEW_AUTO_CONNECT_ENABLED" ]; then
    echo "Updating Tacview runtime config"
    {
        echo "window.tacviewRuntimeConfig = Object.assign({}, window.tacviewRuntimeConfig || {}, {"
        if [ -n "$TACVIEW_BRIDGE_CONTROL_URL" ]; then
            echo "  bridgeControlUrl: '$TACVIEW_BRIDGE_CONTROL_URL',"
        fi
        if [ -n "$TACVIEW_LISTEN_ADDRESS" ]; then
            echo "  listenAddress: '$TACVIEW_LISTEN_ADDRESS',"
        fi
        if [ -n "$TACVIEW_AUTO_CONNECT_ENABLED" ]; then
            echo "  autoConnectEnabled: $TACVIEW_AUTO_CONNECT_ENABLED,"
        fi
        echo "});"
    } > "$TACVIEW_CONFIG_FILE"
fi

# The runtime config changes independently of the Web bundle. Give its script
# URL a content-derived version so browsers do not reuse a config cached by a
# previous deployment.
if [ -f "$CONFIG_DIR/index.js" ] && [ -f "$HTML_FILE" ]; then
    CONFIG_VERSION=$(cksum "$CONFIG_DIR/index.js" | awk '{print $1 "-" $2}')
    sed -i "s|src=\"/js/config/index.js[^\"]*\"|src=\"/js/config/index.js?v=${CONFIG_VERSION}\"|" "$HTML_FILE"
    echo "Runtime config version: $CONFIG_VERSION"
fi

# Execute the CMD from Dockerfile
exec "$@"
