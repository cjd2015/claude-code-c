# 多阶段构建Dockerfile

# 阶段1: 构建阶段
FROM alpine:3.19 AS builder

# 安装构建工具
RUN apk add --no-cache \
    cmake \
    make \
    gcc \
    g++ \
    musl-dev \
    linux-headers \
    git \
    python3 \
    py3-pip

# 设置工作目录
WORKDIR /app

# 复制源代码
COPY . .

# 创建构建目录并编译
RUN mkdir build && \
    cd build && \
    cmake .. -DCMAKE_BUILD_TYPE=Release && \
    make -j$(nproc)

# 阶段2: 运行时阶段
FROM alpine:3.19

# 安装运行时依赖
RUN apk add --no-cache \
    libstdc++ \
    python3 \
    bash

# 创建非root用户
RUN addgroup -S appgroup && \
    adduser -S appuser -G appgroup

# 设置工作目录
WORKDIR /app

# 从构建阶段复制可执行文件
COPY --from=builder /app/build/claude-code-c /usr/local/bin/claude-code-c

# 复制配置文件
COPY --from=builder /app/providers.example.json /app/providers.json
COPY --from=builder /app/README.md /app/

# 创建必要的目录
RUN mkdir -p /app/sessions /app/generated && \
    chown -R appuser:appgroup /app

# 切换到非root用户
USER appuser

# 设置环境变量
ENV CCODE_HOME=/app
ENV PATH=/usr/local/bin:$PATH

# 健康检查
HEALTHCHECK --interval=30s --timeout=10s --start-period=5s --retries=3 \
    CMD claude-code-c doctor || exit 1

# 暴露端口（如果需要）
# EXPOSE 8080

# 设置入口点
ENTRYPOINT ["claude-code-c"]

# 默认命令
CMD ["--help"]