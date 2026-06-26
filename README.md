# Boost.Asio TCP Proxy Prototype

هذا المشروع هو أول Prototype بسيط للـ Proxy باستخدام C++ و Boost.Asio.

الهدف الحالي ليس MITM وليس TLS Termination. الهدف فقط:

```text
Client  --->  TCP Proxy  --->  Target Server
```

يعني الـ Proxy يستقبل اتصال TCP من العميل، يفتح اتصال TCP جديد مع السيرفر الهدف، ثم يمرر البيانات بالاتجاهين.

## لماذا هذا المشروع؟

قبل الدخول في TLS / MITM / PQC لازم نعرف كلفة إضافة Proxy بالنص:

```text
Direct:
Client  --->  Server

With Proxy:
Client  --->  Proxy  --->  Server
```

ثم نقيس الفرق:

```text
Added Latency = Proxy Total Time - Direct Total Time
```

## البنية

```text
boost-asio-tcp-proxy/
  CMakeLists.txt
  README.md
  src/
    main.cpp
  scripts/
    benchmark-local.ps1
    run-local-demo.ps1
```

## المتطلبات

- C++20 compiler
- CMake 3.20+
- Boost مع component اسمه `system`
- على Windows يفضل تثبيت Boost عبر vcpkg

مثال تثبيت عبر vcpkg:

```powershell
vcpkg install boost-asio boost-system
```

## Build

من داخل مجلد المشروع:

```powershell
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE="C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
```

إذا كان Boost مثبتاً ومتاحاً للنظام بدون vcpkg:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

## Run Local Demo

افتح 3 Terminals داخل مجلد المشروع.

### Terminal 1: شغل سيرفر HTTP بسيط

```powershell
python -m http.server 8000
```

### Terminal 2: شغل الـ TCP Proxy

Release:

```powershell
.\build\Release\tcp_proxy.exe 127.0.0.1 9000 127.0.0.1 8000
```

Debug:

```powershell
.\build\Debug\tcp_proxy.exe 127.0.0.1 9000 127.0.0.1 8000
```

المعنى:

```text
Listen: 127.0.0.1:9000
Target: 127.0.0.1:8000
```

### Terminal 3: جرّب الاتصال

Direct:

```powershell
curl.exe http://127.0.0.1:8000/
```

Through Proxy:

```powershell
curl.exe http://127.0.0.1:9000/
```

إذا الاثنين رجعوا نفس النتيجة، فالـ Proxy شغال.

## Benchmark

بعد تشغيل السيرفر والـ Proxy:

```powershell
.\scripts\benchmark-local.ps1 -Iterations 20
```

السكريبت يقيس:

- Direct URL: `http://127.0.0.1:8000/`
- Proxy URL: `http://127.0.0.1:9000/`

ويحسب:

```text
Average Direct
Average Proxy
Added Latency
```

## ملاحظات مهمة

هذا المشروع حالياً:

- لا يفك TLS.
- لا ينشئ Certificates.
- لا يعمل MITM.
- لا يدعم Certificate Pinning bypass.
- لا يضيف PQC.

هو فقط TCP pass-through proxy.

## المرحلة التالية المقترحة

بعد نجاح هذا prototype:

1. قياس latency محلياً.
2. قياس CPU/RAM مع عدد اتصالات أكبر.
3. إضافة Logging أو counters للـ bytes transferred.
4. إضافة config file بدل command-line args.
5. إضافة TLS pass-through test.
6. لاحقاً الانتقال إلى TLS terminating proxy.
7. بعدها MITM proxy.
8. ثم PQC-aware proxy.
