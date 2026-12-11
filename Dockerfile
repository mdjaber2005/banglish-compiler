FROM gcc:latest

RUN apt-get update && apt-get install -y --no-install-recommends libpq-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY backend/ ./backend/
COPY frontend/ ./frontend/

RUN g++ -std=c++17 -O2 -DUSE_LIBPQ -I/usr/include/postgresql \
    -o banglish_server \
    backend/main.cpp backend/lexer.cpp backend/parser.cpp \
    backend/semantic.cpp backend/interpreter.cpp \
    -lpq

EXPOSE 8080
CMD ["./banglish_server"]
