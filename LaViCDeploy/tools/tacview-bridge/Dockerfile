FROM node:20-alpine

WORKDIR /app

ENV NODE_ENV=production \
    LAVIC_BASE_URL=http://lavic-gateway:7980/api/v1 \
    TACVIEW_BRIDGE_CONTROL=0.0.0.0:42673 \
    TACVIEW_LISTEN_ADDRESS=0.0.0.0:42674 \
    LAVIC_TACVIEW_PROTO=/app/proto/AgentPositionInfo.proto \
    ACMI_OUTPUT_DIR=/app/records

COPY package*.json ./
RUN npm ci --omit=dev

COPY src ./src
COPY proto ./proto

RUN mkdir -p /app/records

EXPOSE 42673 42674

CMD ["node", "./src/index.js"]
