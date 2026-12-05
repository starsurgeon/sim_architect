# Ubuntu 24.04 ist der WSL-Host. Dieser Container liefert die Zielumgebung
# Debian 12 / GCC 12 sowie eine einheitliche Versionslinie der Clang-Werkzeuge.
FROM debian:12-slim
ARG DEBIAN_FRONTEND=noninteractive
ARG LLVM_VERSION=23
RUN apt-get update && apt-get install -y --no-install-recommends \
    gcc-12 g++-12 cmake ninja-build gdb git python3 python3-venv \
    ca-certificates curl gnupg pkg-config unzip procps bash \
    && curl --fail --silent --show-error --location \
       https://apt.llvm.org/llvm-snapshot.gpg.key \
       | gpg --dearmor -o /usr/share/keyrings/llvm-archive-keyring.gpg \
    && printf 'deb [signed-by=/usr/share/keyrings/llvm-archive-keyring.gpg] https://apt.llvm.org/bookworm/ llvm-toolchain-bookworm-%s main\n' \
       "${LLVM_VERSION}" > /etc/apt/sources.list.d/llvm.list \
    && apt-get update && apt-get install -y --no-install-recommends \
       clang-${LLVM_VERSION} clangd-${LLVM_VERSION} \
       clang-format-${LLVM_VERSION} clang-tidy-${LLVM_VERSION} \
    && update-alternatives --install /usr/bin/clangd clangd /usr/bin/clangd-${LLVM_VERSION} 100 \
    && update-alternatives --install /usr/bin/clang-format clang-format /usr/bin/clang-format-${LLVM_VERSION} 100 \
    && update-alternatives --install /usr/bin/clang-tidy clang-tidy /usr/bin/clang-tidy-${LLVM_VERSION} 100 \
    && rm -rf /var/lib/apt/lists/*
# Conan bleibt vom Debian-System-Python getrennt. Qt wird über das Projekt
# aus eurem konfigurierten Conan-Remote bezogen, nicht aus Debians Qt 6.4.
RUN python3 -m venv /opt/conan \
    && /opt/conan/bin/pip install --no-cache-dir "conan>=2.20,<3"
ENV PATH="/opt/conan/bin:${PATH}"
# Der Cache liegt im beschreibbaren, Git-ignorierten Projekt-Buildordner und
# bleibt damit auch bei einem Container-Neubau vorhanden.
ENV CONAN_HOME=/workspace/build/conan-home
# Kein Build als root: erzeugte Dateien sollen dem Entwickler gehören.
ARG USER_UID=1000
ARG USER_GID=1000
RUN groupadd --gid ${USER_GID} developer \
    && useradd --uid ${USER_UID} --gid ${USER_GID} --create-home --shell /bin/bash developer \
    && mkdir -p /workspace && chown developer:developer /workspace
ENV CC=gcc-12 CXX=g++-12
USER developer
WORKDIR /workspace
CMD ["/bin/bash"]
