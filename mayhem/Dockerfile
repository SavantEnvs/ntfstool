# Commit image for ntfstool: the Windows forensic tool's image-parsing library (disk/volume images,
# MBR/GPT, NTFS MFT records, data runs, indexes) built for Linux against a Win32 shim in mayhem/compat.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# Upstream's vcpkg dependencies: openssl and nlohmann-json from apt; distorm and cppcoro (not usable
# from apt: Debian's libdistorm3.so is a Python extension, cppcoro is not packaged) are fetched at
# pinned commits into /opt/toolchains/deps.
USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends libssl-dev nlohmann-json3-dev git ca-certificates \
 && rm -rf /var/lib/apt/lists/*
ARG CPPCORO_COMMIT=8642e98596a92be30a2b061d3ed306d959d3214e
RUN d=/opt/toolchains/deps/cppcoro-8642e98 && git clone -q https://github.com/andreasbuhr/cppcoro "$d/src" \
 && git -C "$d/src" checkout -q "$CPPCORO_COMMIT" && rm -rf "$d/src/.git" && chmod -R a+rX "$d"
# distorm 3.5.2b
ARG DISTORM_COMMIT=ed2d3916a83998c9de83924855a6e9ff40f9f17d
RUN d=/opt/toolchains/deps/distorm-3.5.2b && git clone -q https://github.com/gdabah/distorm "$d/src" \
 && git -C "$d/src" checkout -q "$DISTORM_COMMIT" && rm -rf "$d/src/.git" \
 && mkdir -p "$d/include" "$d/lib" /tmp/distorm-build && cd /tmp/distorm-build \
 && for f in "$d"/src/src/*.c; do clang -O2 -g -gdwarf-3 -c "$f" -I "$d/src/include" -o "$(basename "$f" .c).o"; done \
 && ar rcs "$d/lib/libdistorm3.a" ./*.o && cp "$d"/src/include/*.h "$d/include/" \
 && cd / && rm -rf /tmp/distorm-build && chmod -R a+rX "$d"

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh — repo ships no functional tests"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
