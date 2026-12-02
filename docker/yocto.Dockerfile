FROM ubuntu:24.04
ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential chrpath cpio debianutils diffstat file gawk gcc git \
    iputils-ping libacl1 libcrypt-dev locales python3 python3-git python3-jinja2 \
    python3-pexpect python3-pip python3-subunit socat texinfo unzip wget xz-utils \
    zstd lz4 liblz4-tool ca-certificates bzip2 patch perl rpcsvc-proto \
    && locale-gen en_US.UTF-8 && rm -rf /var/lib/apt/lists/*
ENV LANG=en_US.UTF-8 LC_ALL=en_US.UTF-8
ARG HOST_UID=1000
ARG HOST_GID=1000
RUN if ! getent group "$HOST_GID"; then groupadd -g "$HOST_GID" builder; fi \
    && if ! getent passwd "$HOST_UID"; then useradd -m -u "$HOST_UID" -g "$HOST_GID" builder; fi \
    && mkdir -p /build-home && chown "$HOST_UID:$HOST_GID" /build-home
ENV HOME=/build-home
USER ${HOST_UID}:${HOST_GID}
WORKDIR /work
