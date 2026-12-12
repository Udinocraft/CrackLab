# Servidor do CrackLab (back-end em C) para hospedagem em container,
# por exemplo no Render. Contexto de build: a raiz do repositorio.
#
#   docker build -t cracklab .
#   docker run -p 8080:8080 cracklab
#
# A porta vem da variavel PORT (o Render define sozinho). O servidor roda
# em modo publico (--host 0.0.0.0): nao grava historico em disco e o
# placar fica no navegador de cada jogador.

FROM ubuntu:24.04 AS build
RUN apt-get update \
 && apt-get install -y --no-install-recommends gcc libc6-dev cmake make \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY CrackLab/ .
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
 && cmake --build build -j"$(nproc)"

FROM ubuntu:24.04
RUN useradd --system --no-create-home --shell /usr/sbin/nologin cracklab
WORKDIR /app
COPY --from=build /src/build/cracklab /app/cracklab
COPY CrackLab/web /app/web
USER cracklab
ENV PORT=8080
EXPOSE 8080
CMD ["/app/cracklab", "--host", "0.0.0.0", "--web", "/app/web"]
