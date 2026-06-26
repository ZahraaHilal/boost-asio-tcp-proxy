# Quick Start

```powershell
cd boost-asio-tcp-proxy

# Configure, with vcpkg if needed
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake"

# Build
cmake --build build --config Release

# Terminal 1
python -m http.server 8000

# Terminal 2
.\build\Release\tcp_proxy.exe 127.0.0.1 9000 127.0.0.1 8000

# Terminal 3
.\scripts\benchmark-local.ps1 -Iterations 20
```

Direct URL:

```powershell
curl.exe http://127.0.0.1:8000/
```

Proxy URL:

```powershell
curl.exe http://127.0.0.1:9000/
```
