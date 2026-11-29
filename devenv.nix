{ pkgs, lib, config, inputs, ... }:

let
  gpuLibs = with pkgs; [
    metis
    cudaPackages.cudatoolkit
    linuxPackages.nvidia_x11
    libGL
    libGLU
    freeglut
    glew
    glfw
    stdenv.cc.cc.lib
  ];
in {
  packages = with pkgs; [
    gcc
    gnumake
    cmake
    gdb
    glm
    metis

    pkg-config
    llvmPackages.clang-tools
    compiledb

    cudaPackages.cudatoolkit
    glfw
    glew
    libGL
    freeglut
    libGLU

    xorg.libX11
    xorg.libXrandr
    xorg.libXinerama
    xorg.libXcursor
    xorg.libXi
  ];

  languages.python = {
    enable = true;
    package = pkgs.python312;
    venv.enable = true;
    venv.requirements = ''
      matplotlib
    '';
  };
  
  env = {
    CUDA_PATH = "${pkgs.cudaPackages.cudatoolkit}";
    LD_LIBRARY_PATH = lib.makeLibraryPath gpuLibs;
  };

#  env.LD_LIBRARY_PATH = lib.makeLibraryPath gpuLibs;
  enterShell = ''echo "CUDA_PATH: $CUDA_PATH"'';
}
