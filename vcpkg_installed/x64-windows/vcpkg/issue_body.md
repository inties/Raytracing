Package: opengl:x64-windows@2022-12-04#3

**Host Environment**

- Host: x64-windows
- Compiler: MSVC 19.42.34435.0
-    vcpkg-tool version: 2024-09-30-ab8988503c7cffabfd440b243a383c0a352a023d
    vcpkg-readonly: true
    vcpkg-scripts version: 2960d7d80e8d09c84ae8abf15c12196c2ca7d39a

**To Reproduce**

`vcpkg install `

**Failure logs**

```
-- Installing: E:/Learning/Rendering/openglRaytracing/vcpkg_installed/x64-windows/vcpkg/pkgs/opengl_x64-windows/include/GL/gl.h
-- Installing: E:/Learning/Rendering/openglRaytracing/vcpkg_installed/x64-windows/vcpkg/pkgs/opengl_x64-windows/include/GL/glu.h
-- Installing: E:/Learning/Rendering/openglRaytracing/vcpkg_installed/x64-windows/vcpkg/pkgs/opengl_x64-windows/lib/OpenGL32.Lib
-- Installing: E:/Learning/Rendering/openglRaytracing/vcpkg_installed/x64-windows/vcpkg/pkgs/opengl_x64-windows/lib/GlU32.Lib
-- Installing: E:/Learning/Rendering/openglRaytracing/vcpkg_installed/x64-windows/vcpkg/pkgs/opengl_x64-windows/debug/lib/OpenGL32.Lib
-- Installing: E:/Learning/Rendering/openglRaytracing/vcpkg_installed/x64-windows/vcpkg/pkgs/opengl_x64-windows/debug/lib/GlU32.Lib
-- Fixing pkgconfig file: E:/Learning/Rendering/openglRaytracing/vcpkg_installed/x64-windows/vcpkg/pkgs/opengl_x64-windows/lib/pkgconfig/glu.pc
-- Fixing pkgconfig file: E:/Learning/Rendering/openglRaytracing/vcpkg_installed/x64-windows/vcpkg/pkgs/opengl_x64-windows/lib/pkgconfig/opengl.pc
-- Using cached msys2-mingw-w64-x86_64-pkgconf-1~2.2.0-1-any.pkg.tar.zst.
-- Downloading https://mirror.msys2.org/msys/x86_64/msys2-runtime-3.5.3-3-x86_64.pkg.tar.zst;https://repo.msys2.org/msys/x86_64/msys2-runtime-3.5.3-3-x86_64.pkg.tar.zst;https://mirror.yandex.ru/mirrors/msys2/msys/x86_64/msys2-runtime-3.5.3-3-x86_64.pkg.tar.zst;https://mirrors.tuna.tsinghua.edu.cn/msys2/msys/x86_64/msys2-runtime-3.5.3-3-x86_64.pkg.tar.zst;https://mirrors.ustc.edu.cn/msys2/msys/x86_64/msys2-runtime-3.5.3-3-x86_64.pkg.tar.zst;https://mirror.selfnet.de/msys2/msys/x86_64/msys2-runtime-3.5.3-3-x86_64.pkg.tar.zst -> msys2-msys2-runtime-3.5.3-3-x86_64.pkg.tar.zst...
[DEBUG] To include the environment variables in debug output, pass --debug-env
[DEBUG] Trying to load bundleconfig from C:\Program Files\Microsoft Visual Studio\2022\Community\VC\vcpkg\vcpkg-bundle.json
[DEBUG] Bundle config: readonly=true, usegitregistry=true, embeddedsha=2960d7d80e8d09c84ae8abf15c12196c2ca7d39a, deployment=VisualStudio, vsversion=17.0
[DEBUG] VS telemetry opted in at SOFTWARE\WOW6432Node\Microsoft\VSCommon\17.0\SQM\\OptIn
[DEBUG] Metrics enabled.
[DEBUG] Feature flag 'binarycaching' unset
[DEBUG] Feature flag 'compilertracking' unset
[DEBUG] Feature flag 'registries' unset
[DEBUG] Feature flag 'versions' unset
[DEBUG] Feature flag 'dependencygraph' unset
[DEBUG] Trying to hash C:\Users\邓力源\AppData\Local\vcpkg\downloads\msys2-msys2-runtime-3.5.3-3-x86_64.pkg.tar.zst.22080.part
[DEBUG] C:\Users\邓力源\AppData\Local\vcpkg\downloads\msys2-msys2-runtime-3.5.3-3-x86_64.pkg.tar.zst.22080.part has hash 35fd12556a53aa57d8f9500c5c98d5e1fc64c6fbba34cc97e2ff78893e5b1b63c417bc1c8d1e62b26b2a93aef120fa1f9f82aad67dff4cc44af169d0d29d68f7
Downloading https://mirror.msys2.org/msys/x86_64/msys2-runtime-3.5.3-3-x86_64.pkg.tar.zst
[DEBUG] D:\a\_work\1\s\src\vcpkg\commands.download.cpp(148): 
create_or_get_temp_directory(): 拒绝访问。

CMake Error at scripts/cmake/vcpkg_download_distfile.cmake:32 (message):
      
      Failed to download file with error: 1
      If you are using a proxy, please check your proxy setting. Possible causes are:
      
      1. You are actually using an HTTP proxy, but setting HTTPS_PROXY variable
         to `https://address:port`. This is not correct, because `https://` prefix
         claims the proxy is an HTTPS proxy, while your proxy (v2ray, shadowsocksr
         , etc..) is an HTTP proxy. Try setting `http://address:port` to both
         HTTP_PROXY and HTTPS_PROXY instead.
      
      2. If you are using Windows, vcpkg will automatically use your Windows IE Proxy Settings
         set by your proxy software. See https://github.com/microsoft/vcpkg-tool/pull/77
         The value set by your proxy might be wrong, or have same `https://` prefix issue.
      
      3. Your proxy's remote server is out of service.
      
      If you've tried directly download the link, and believe this is not a temporary
      download server failure, please submit an issue at https://github.com/Microsoft/vcpkg/issues
      to report this upstream download server failure.
      

Call Stack (most recent call first):
  scripts/cmake/vcpkg_download_distfile.cmake:270 (z_vcpkg_download_distfile_show_proxy_and_fail)
  scripts/cmake/vcpkg_acquire_msys.cmake:25 (vcpkg_download_distfile)
  scripts/cmake/vcpkg_acquire_msys.cmake:124 (z_vcpkg_acquire_msys_download_package)
  scripts/cmake/vcpkg_acquire_msys.cmake:212 (z_vcpkg_acquire_msys_download_packages)
  scripts/cmake/vcpkg_find_acquire_program(PKGCONFIG).cmake:52 (vcpkg_acquire_msys)
  scripts/cmake/vcpkg_find_acquire_program.cmake:121 (include)
  scripts/cmake/vcpkg_fixup_pkgconfig.cmake:193 (vcpkg_find_acquire_program)
  C:/Users/邓力源/AppData/Local/vcpkg/registries/git-trees/c3ae71738f88449ebcd781cef60d9a253fa091d4/portfile.cmake:56 (vcpkg_fixup_pkgconfig)
  scripts/ports.cmake:192 (include)



```

**Additional context**

<details><summary>vcpkg.json</summary>

```
{
  "dependencies": [
    "freeglut",
    "soil2"
  ],
  "builtin-baseline": "41c447cc210dc39aa85d4a5f58b4a1b9e573b3dc"
}

```
</details>
