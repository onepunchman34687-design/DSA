# FriendSpace C backend
FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends gcc make libc6-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY backend/src/c ./src/c
COPY backend/Makefile ./
RUN make

FROM debian:bookworm-slim
WORKDIR /app
COPY --from=build /app/friendspace ./
ENV PORT=8080
ENV CORS_ORIGIN=https://dsa-clau.vercel.app
EXPOSE 8080
CMD ["./friendspace"]
