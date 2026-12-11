#!/usr/bin/env python3
import subprocess, sys, os, webbrowser, threading, platform

ROOT = os.path.dirname(os.path.abspath(__file__))
os.chdir(ROOT)
os.makedirs("build", exist_ok=True)

sources = [
    "backend/main.cpp", "backend/lexer.cpp", "backend/parser.cpp",
    "backend/semantic.cpp", "backend/interpreter.cpp",
]
exe = "build/banglish_server.exe" if platform.system() == "Windows" else "build/banglish_server"

cmd = ["g++", "-std=c++17", "-O2", "-o", exe, *sources]
if platform.system() == "Windows":
    cmd += ["-lws2_32"]

print("Building:", " ".join(cmd))
r = subprocess.run(cmd)
if r.returncode != 0:
    print("Build FAILED.")
    sys.exit(1)

print("Starting http://localhost:8080")
threading.Timer(1.0, lambda: webbrowser.open("http://localhost:8080")).start()
subprocess.run([exe])
