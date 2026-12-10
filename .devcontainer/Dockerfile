# Das Backend braucht aktuell nur QtCore. Diese eigene Build-Stufe bezieht
# exakt Qt 6.11.2 aus dem offiziellen Archiv; kein interner Conan-Server nötig.
FROM debian:12-slim AS qt-builder
ARG DEBIAN_FRONTEND=noninteractive
ARG QT_BUILD_JOBS=2
RUN apt-get update && apt-get install -y --no-install-recommends \
    gcc-12 g++-12 cmake ninja-build python3 ca-certificates pkg-config \
    && rm -rf /var/lib/apt/lists/*
COPY scripts/build_qt.py /tmp/build_qt.py
RUN python3 /tmp/build_qt.py --prefix /opt/qt/6.11.2 \
    --work-dir /tmp/qt-source --jobs ${QT_BUILD_JOBS} \
    --cc /usr/bin/gcc-12 --cxx /usr/bin/g++-12

# Ubuntu 24.04 ist der WSL-Host. Dieser Container liefert die Zielumgebung
# Debian 12 / GCC 12 sowie eine einheitliche Versionslinie der Clang-Werkzeuge.
FROM debian:12-slim AS development
ARG DEBIAN_FRONTEND=noninteractive
ARG LLVM_VERSION=23
RUN apt-get update && apt-get install -y --no-install-recommends \
    gcc-12 g++-12 make cmake ninja-build gdb git python3 python3-venv \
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
# Conan bleibt für weitere Pakete und explizite Conan-Presets verfügbar.
# Der normale Backend-Build verwendet die QtCore-SDK aus der ersten Stufe.
RUN python3 -m venv /opt/conan \
    && /opt/conan/bin/pip install --no-cache-dir "conan>=2.20,<3"
ENV PATH="/opt/conan/bin:${PATH}"
# Der Cache liegt im beschreibbaren, Git-ignorierten Projekt-Buildordner und
# bleibt damit auch bei einem Container-Neubau vorhanden.
ENV CONAN_HOME=/workspace/build/conan-home
COPY --from=qt-builder /opt/qt/6.11.2 /opt/qt/6.11.2
ENV SIM_QT_PREFIX=/opt/qt/6.11.2
ENV CMAKE_PREFIX_PATH=/opt/qt/6.11.2
# Die Qt-Printer werden aus einer festgelegten KDevelop-Version geladen.
# Die systemweite Initialisierung gilt auch für normales GDB und Attach.
COPY tools/gdb /opt/sim-debug/
RUN python3 /opt/sim-debug/install_printers.py --destination /opt/sim-debug/qt-printers \
    && mkdir -p /etc/gdb \
    && printf '\n# SIM: Qt-Pretty-Printer\nsource /opt/sim-debug/load_qt_printers.py\n' >> /etc/gdb/gdbinit \
    && gdb -q -batch -ex 'python import gdb; assert getattr(gdb, "_sim_architect_qt_printer", None) is not None'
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

# Opt-in-Ziel für die echte SEN-Anbindung. Der bisherige Qt-/Kern-Container
# bleibt als Ziel development verfügbar und benötigt keinen SEN-Build.
FROM debian:12-slim AS sen-builder
ARG DEBIAN_FRONTEND=noninteractive
ARG SEN_BUILD_JOBS=2
# Conan baut auch Autotools-Abhängigkeiten wie libtool. Dafür ist GNU make
# nötig; Ninja ist nur für die CMake-Projekte zuständig.
RUN apt-get update && apt-get install -y --no-install-recommends \
    gcc-12 g++-12 make cmake ninja-build git python3 python3-venv \
    ca-certificates pkg-config binutils \
    && rm -rf /var/lib/apt/lists/*
RUN python3 -m venv /opt/conan \
    && /opt/conan/bin/pip install --no-cache-dir "conan>=2.20,<3"
ENV PATH="/opt/conan/bin:${PATH}"
COPY scripts/build_sen.py /tmp/sim-sen/scripts/build_sen.py
COPY conan/sen-gcc12 /tmp/sim-sen/conan/sen-gcc12
RUN python3 /tmp/sim-sen/scripts/build_sen.py --prefix /opt/sen/0.7.1 \
    --work-dir /tmp/sen-build --jobs ${SEN_BUILD_JOBS}

FROM development AS development-sen
USER root
COPY --from=sen-builder /opt/sen/0.7.1 /opt/sen/0.7.1
ENV SIM_SEN_PREFIX=/opt/sen/0.7.1
ENV PATH="/opt/sen/0.7.1/bin:${PATH}"
ENV LD_LIBRARY_PATH=/opt/sen/0.7.1/lib
# Der Kopiertest läuft ohne den privaten Conan-Cache der Build-Stufe.
RUN LD_LIBRARY_PATH=/opt/sen/0.7.1/lib /opt/sen/0.7.1/bin/sen --version
USER developer

# Eigenes GUI-Ziel: der schnelle QtCore-Container bleibt unverändert wählbar.
FROM qt-builder AS qt-quick-builder
ARG DEBIAN_FRONTEND=noninteractive
ARG QT_BUILD_JOBS=2
RUN apt-get update && apt-get install -y --no-install-recommends \
    libfontconfig1-dev libfreetype-dev libx11-xcb-dev libxkbcommon-x11-dev \
    libxcb1-dev libxcb-util-dev libxcb-shm0-dev libxcb-sync-dev libxcb-xinput-dev \
    libxcb-cursor-dev libxcb-icccm4-dev libxcb-image0-dev libxcb-keysyms1-dev \
    libxcb-randr0-dev libxcb-render-util0-dev libxcb-shape0-dev \
    libxcb-xfixes0-dev libxcb-xinerama0-dev libxcb-xkb-dev \
    && rm -rf /var/lib/apt/lists/*
COPY scripts/build_qt.py /tmp/build_qt.py
RUN python3 /tmp/build_qt.py --modules quick --prefix /opt/qt/6.11.2 \
    --work-dir /tmp/qt-source --jobs ${QT_BUILD_JOBS} \
    --cc /usr/bin/gcc-12 --cxx /usr/bin/g++-12

FROM development AS development-qml
USER root
RUN apt-get update && apt-get install -y --no-install-recommends \
    libfontconfig1 libfreetype6 fonts-dejavu-core libx11-xcb1 libxkbcommon-x11-0 \
    libxcb-cursor0 libxcb-icccm4 libxcb-image0 libxcb-keysyms1 \
    libxcb-render-util0 libxcb-xinerama0 libxcb-xkb1 libxcb-randr0 \
    libxcb-shape0 libxcb-sync1 libxcb-xfixes0 libxcb-xinput0 libxcb-util1 \
    && rm -rf /var/lib/apt/lists/*
COPY --from=qt-quick-builder /opt/qt/6.11.2 /opt/qt/6.11.2
ENV QT_QUICK_BACKEND=software
USER developer

FROM development-qml AS development-sen-qml
USER root
COPY --from=sen-builder /opt/sen/0.7.1 /opt/sen/0.7.1
ENV SIM_SEN_PREFIX=/opt/sen/0.7.1
ENV PATH="/opt/sen/0.7.1/bin:${PATH}"
ENV LD_LIBRARY_PATH=/opt/sen/0.7.1/lib
RUN LD_LIBRARY_PATH=/opt/sen/0.7.1/lib /opt/sen/0.7.1/bin/sen --version
USER developer
