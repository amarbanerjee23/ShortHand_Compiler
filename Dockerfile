FROM ubuntu:24.04 AS builder

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get -o Acquire::Retries=3 -o Acquire::http::Timeout=20 -o Acquire::https::Timeout=20 update --error-on=any \
  && apt-get -o Acquire::Retries=3 -o Acquire::http::Timeout=20 -o Acquire::https::Timeout=20 install -y --no-install-recommends \
    build-essential \
    make \
    g++ \
    flex \
    bison \
    libfl-dev \
    ccache \
    llvm \
    llvm-dev \
    clang \
    cmake \
    ninja-build \
    libssl-dev \
    openssl \
    python3 \
    jq \
    curl \
    ca-certificates \
  && rm -rf /var/lib/apt/lists/*

WORKDIR /opt/shorthand
COPY . .
RUN bash scripts/install_ci_onnxruntime_cpu.sh /opt/onnxruntime \
  && ONNXRUNTIME_ROOT=/opt/onnxruntime make -C Compiler_new_ws/Short_Hand/src compiler green_ai_tool runtime_lib serving_worker ai_app \
  && test -x Compiler_new_ws/Short_Hand/build/short_hand \
  && test -x Compiler_new_ws/Short_Hand/build/short_ai_app \
  && test -s Compiler_new_ws/Short_Hand/build/libshorthand_runtime.a \
  && test -x Compiler_new_ws/Short_Hand/build/shorthand_serving_worker

FROM ubuntu:24.04 AS runtime

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get -o Acquire::Retries=3 -o Acquire::http::Timeout=20 -o Acquire::https::Timeout=20 update --error-on=any \
  && apt-get -o Acquire::Retries=3 -o Acquire::http::Timeout=20 -o Acquire::https::Timeout=20 install -y --no-install-recommends \
    ca-certificates \
    clang \
    libfl2 \
    llvm \
  && rm -rf /var/lib/apt/lists/* \
  && groupadd --gid 10001 shorthand \
  && useradd --uid 10001 --gid 10001 --no-create-home --shell /usr/sbin/nologin shorthand \
  && mkdir -p /opt/shorthand/Compiler_new_ws/Short_Hand /opt/shorthand/smoke /opt/onnxruntime/lib \
  && chown -R 10001:10001 /opt/shorthand /opt/onnxruntime

WORKDIR /opt/shorthand
COPY --from=builder --chown=10001:10001 /opt/shorthand/Compiler_new_ws/Short_Hand/build /opt/shorthand/Compiler_new_ws/Short_Hand/build
COPY --from=builder --chown=10001:10001 /opt/shorthand/tests/semantic/differential/core_control.short /opt/shorthand/smoke/core_control.short
COPY --from=builder --chown=10001:10001 /opt/shorthand/tests/semantic/differential/core_control.expected /opt/shorthand/smoke/core_control.expected
COPY --from=builder --chown=10001:10001 /opt/onnxruntime/lib /opt/onnxruntime/lib
COPY --from=builder --chown=10001:10001 /opt/onnxruntime/LICENSE /opt/onnxruntime/ThirdPartyNotices.txt /opt/onnxruntime/VERSION_NUMBER /opt/onnxruntime/
RUN printf '%s\n' '/opt/onnxruntime/lib' > /etc/ld.so.conf.d/onnxruntime.conf \
  && ldconfig

ENV PATH="/opt/shorthand/Compiler_new_ws/Short_Hand/build:${PATH}" \
    HOME="/tmp" \
    ONNXRUNTIME_ROOT="/opt/onnxruntime" \
    LD_LIBRARY_PATH="/opt/onnxruntime/lib" \
    SHORTHAND_RUNTIME_LIB="/opt/shorthand/Compiler_new_ws/Short_Hand/build/libshorthand_runtime.a" \
    SHORTHAND_NATIVE_LINKER="clang++"

LABEL org.opencontainers.image.title="ShortHand Compiler" \
      org.opencontainers.image.description="Hardened ShortHand compiler/runtime image" \
      org.opencontainers.image.source="https://github.com/amarbanerjee23/ShortHand_Compiler"

USER 10001:10001

HEALTHCHECK --interval=30s --timeout=5s --start-period=10s --retries=3 \
  CMD ["/opt/shorthand/Compiler_new_ws/Short_Hand/build/shorthand_serving_worker", "probe", "--state-file", "/tmp/shorthand-serving-health.json", "--live"]

# The worker is an operational host for the bounded serving scheduler. It does
# not expose public ingress; an authenticated host adapter remains a separate
# deployment responsibility.
CMD ["/opt/shorthand/Compiler_new_ws/Short_Hand/build/shorthand_serving_worker", "serve", "--tenant", "default", "--state-file", "/tmp/shorthand-serving-health.json", "--workers", "2", "--queue-capacity", "64", "--max-in-flight", "66", "--max-request-bytes", "1048576", "--max-response-bytes", "1048576", "--max-in-flight-request-bytes", "67108864", "--max-retained-result-bytes", "67108864", "--max-deadline-ms", "30000", "--grace-ms", "15000"]
