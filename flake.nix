{
  description = "Windows Win32 GDI Development with MinGW, Wine and clangd";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-26.05";

  outputs = {
    self,
    nixpkgs,
  }: let
    system = "x86_64-linux";
    pkgs = import nixpkgs {inherit system;};

    mingw = pkgs.pkgsCross.mingwW64;

    llvm = pkgs.llvmPackages;

    clangResourceDir = "${llvm.clang-unwrapped.lib}/lib/clang/${pkgs.lib.versions.major llvm.clang-unwrapped.version}";

    gccFullVersion = let
      cxxRoot = "${mingw.stdenv.cc.cc}/include/c++";
      entries = builtins.readDir cxxRoot;

      matches = builtins.filter (n: builtins.match "[0-9]+\\.[0-9]+.*" n != null) (
        builtins.attrNames entries
      );
    in
      builtins.head matches;

    mingwHeaders = mingw.windows.mingw_w64_headers;

    cxxStdlib = "${mingw.stdenv.cc.cc}/include/c++/${gccFullVersion}";

    wgpp = pkgs.writeShellScriptBin "wg++" ''
      C_INCLUDE_PATH="" CPLUS_INCLUDE_PATH="" CPATH="" \
      NIX_CFLAGS_COMPILE="-isystem ${mingw.windows.mcfgthreads.dev}/include" \
      ${mingw.stdenv.cc}/bin/x86_64-w64-mingw32-g++ "$@" \
        -I${mingwHeaders}/include \
        -I${mingw.windows.pthreads}/include \
        -I${mingw.windows.mcfgthreads.dev}/include \
        -I${mingw.stdenv.cc}/include \
        -L${mingw.windows.pthreads}/lib \
        -L${mingw.windows.mcfgthreads}/lib \
        -static \
        -lgdi32 -luser32 -lkernel32 -lcomdlg32 -lole32 -luuid
    '';

    wgcc = pkgs.writeShellScriptBin "wgcc" ''
      C_INCLUDE_PATH="" CPLUS_INCLUDE_PATH="" CPATH="" \
      NIX_CFLAGS_COMPILE="-isystem ${mingw.windows.mcfgthreads.dev}/include" \
      ${mingw.stdenv.cc}/bin/x86_64-w64-mingw32-gcc "$@" \
        -I${mingwHeaders}/include \
        -I${mingw.windows.pthreads}/include \
        -I${mingw.windows.mcfgthreads.dev}/include \
        -I${mingw.stdenv.cc}/include \
        -L${mingw.windows.pthreads}/lib \
        -L${mingw.windows.mcfgthreads}/lib \
        -static \
        -lgdi32 -luser32 -lkernel32 -lcomdlg32 -lole32 -luuid
    '';

    mingwIncludeFlags = [
      # Threading
      "-isystem${mingw.windows.mcfgthreads.dev}/include"
      "-isystem${mingw.windows.pthreads}/include"

      # C++ standard library
      "-isystem${cxxStdlib}"
      "-isystem${cxxStdlib}/x86_64-w64-mingw32"
      "-isystem${cxxStdlib}/backward"

      # Windows SDK / MinGW headers
      "-isystem${mingwHeaders}/include"

      # GCC internal headers
      "-isystem${mingw.stdenv.cc.cc}/include"

      # Clang builtin headers
      "-isystem${clangResourceDir}/include"
    ];

    clangdYaml = pkgs.writeText "clangd.yaml" ''
      CompileFlags:
        Compiler: x86_64-w64-mingw32-g++
        Add:
          - --target=x86_64-w64-mingw32
          - -nostdinc++
          - -nostdlibinc
          - -resource-dir=${clangResourceDir}
          - -std=c++17
          - -mwindows
          - -I.
          - -Wall
          - -Wextra
      ${pkgs.lib.concatMapStrings (f: "    - ${f}\n") mingwIncludeFlags}
      Diagnostics:
        Suppress:
          - unknown-argument
      Completion:
        HeaderInsertion: Never
    '';

    wine = pkgs.wineWow64Packages.stable.override {
      vulkanSupport = true;
      waylandSupport = true;
    };
  in {
    packages.${system} = {
      wgcc = wgcc;
      wgpp = wgpp;
      clangd-config = clangdYaml;
      default = wgpp;
    };

    devShells.${system}.default = pkgs.mkShell {
      packages = [
        mingw.stdenv.cc
        wgcc
        wgpp
        wine
        pkgs.cmake
        pkgs.gnumake
      ];

      shellHook = ''
        # The generated NIX_LDFLAGS injects an rpath into the project path,
        # and the project path contains spaces, so the MinGW linker splits
        # it into nonexistent -L arguments. Replace it with the library dirs
        # this project actually needs.
        export NIX_LDFLAGS="-L${mingw.windows.mcfgthreads}/lib -L${mingw.windows.pthreads}/lib"

        # Default to MinGW cross-compilers so cmake builds Windows binaries.
        export CC=x86_64-w64-mingw32-gcc
        export CXX=x86_64-w64-mingw32-g++

        # Make MinGW runtime DLLs discoverable by Wine.
        _mingw_gcc_dll_dir="$(dirname "$(x86_64-w64-mingw32-g++ -print-file-name=libstdc++-6.dll)")"
        _mingw_mcfg_dll_dir="${mingw.windows.mcfgthreads}/bin"
        export WINEPATH="$_mingw_gcc_dll_dir;$_mingw_mcfg_dll_dir''${WINEPATH:+;$WINEPATH}"

        if [ ! -e .clangd ]; then
          cp ${clangdYaml} .clangd
          echo "Created Windows clangd configuration."
        else
          echo "Existing .clangd preserved."
        fi

        echo ""
        echo "MinGW configuration:"
        echo "  GCC version: ${gccFullVersion}"
        echo "  C++ stdlib:  ${cxxStdlib}"
        echo "  Headers:     ${mingwHeaders}/include"
        echo ""

        test -f ${cxxStdlib}/stdlib.h \
          && echo "C++ stdlib shim: FOUND" \
          || echo "C++ stdlib shim: MISSING"

        test -f ${mingwHeaders}/include/stdlib.h \
          && echo "C stdlib header: FOUND" \
          || echo "C stdlib header: MISSING"
      '';
    };
  };
}
