# Banglish Compiler

A compiler for a small programming language with Banglish keywords, with a C++ backend
(lexer, parser, semantic analyzer, interpreter) and a web frontend.

## Local run (Windows)

1. Install MinGW-w64 g++ (must be on PATH). Verify: `g++ --version`
2. Double-click `run.bat`.
3. Browser opens `http://localhost:8080`.

## Local run (macOS/Linux)

1. Install g++. Verify: `g++ --version`
2. `python3 run.py`

## Language keywords

| Concept | Keyword |
|---------|---------|
| Declare | `dhoro` |
| Print   | `likho` |
| Input   | `poro()` |
| If/else | `jodi` / `nahole` |
| While   | `jotokkhon` |
| Function| `kaj` |
| Return  | `ferot` |

## Deploy

- Backend: Render (Web Service, Docker), env var `DATABASE_URL` = Neon PostgreSQL string.
- Frontend: Vercel (Root Directory = `frontend`).
- After Render deploy, replace `YOUR-RENDER-SERVICE` in `frontend/app.js`.

## Test suite

- Valid: `tests/valid/*.bang`
- Errors: `tests/errors/*.bang`
