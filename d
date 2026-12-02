[1mdiff --git a/.editorconfig b/.editorconfig[m
[1mnew file mode 100644[m
[1mindex 0000000..c73b044[m
[1m--- /dev/null[m
[1m+++ b/.editorconfig[m
[36m@@ -0,0 +1,53 @@[m
[32m+[m[32m# ==================================================[m
[32m+[m[32m# EnergiCore - Editor Configuration[m
[32m+[m[32m# ==================================================[m
[32m+[m
[32m+[m[32mroot = true[m
[32m+[m
[32m+[m[32m[*][m
[32m+[m[32mcharset = utf-8[m
[32m+[m[32mend_of_line = lf[m
[32m+[m[32minsert_final_newline = true[m
[32m+[m[32mtrim_trailing_whitespace = true[m
[32m+[m[32mindent_style = space[m
[32m+[m[32mindent_size = 4[m
[32m+[m
[32m+[m[32m# C and C++ source files.[m
[32m+[m[32m[*.{c,cpp,h,hpp}][m
[32m+[m[32mindent_style = space[m
[32m+[m[32mindent_size = 4[m
[32m+[m
[32m+[m[32m# CMake files.[m
[32m+[m[32m[CMakeLists.txt][m
[32m+[m[32mindent_size = 4[m
[32m+[m
[32m+[m[32m[*.cmake][m
[32m+[m[32mindent_size = 4[m
[32m+[m
[32m+[m[32m# Python scripts.[m
[32m+[m[32m[*.py][m
[32m+[m[32mindent_size = 4[m
[32m+[m
[32m+[m[32m# Shell scripts.[m
[32m+[m[32m[*.sh][m
[32m+[m[32mindent_size = 4[m
[32m+[m
[32m+[m[32m# YAML configuration.[m
[32m+[m[32m[*.{yml,yaml}][m
[32m+[m[32mindent_size = 2[m
[32m+[m
[32m+[m[32m# JSON configuration.[m
[32m+[m[32m[*.json][m
[32m+[m[32mindent_size = 2[m
[32m+[m
[32m+[m[32m# Markdown documentation.[m
[32m+[m[32m[*.md][m
[32m+[m[32mtrim_trailing_whitespace = false[m
[32m+[m
[32m+[m[32m# Makefiles require tab indentation.[m
[32m+[m[32m[Makefile][m
[32m+[m[32mindent_style = tab[m
[32m+[m
[32m+[m[32m# Windows scripts.[m
[32m+[m[32m[*.{bat,cmd}][m
[32m+[m[32mend_of_line = crlf[m
\ No newline at end of file[m
[1mdiff --git a/.gitattributes b/.gitattributes[m
[1mnew file mode 100644[m
[1mindex 0000000..467288e[m
[1m--- /dev/null[m
[1m+++ b/.gitattributes[m
[36m@@ -0,0 +1,72 @@[m
[32m+[m[32m# ==================================================[m
[32m+[m[32m# EnergiCore - Git Attributes Configuration[m
[32m+[m[32m# ==================================================[m
[32m+[m
[32m+[m[32m# Normalize text files and use Linux line endings.[m
[32m+[m[32m* text=auto eol=lf[m
[32m+[m
[32m+[m[32m# C and C++ source files.[m
[32m+[m[32m*.c text eol=lf[m
[32m+[m[32m*.cpp text eol=lf[m
[32m+[m[32m*.h text eol=lf[m
[32m+[m[32m*.hpp text eol=lf[m
[32m+[m
[32m+[m[32m# Build system files.[m
[32m+[m[32mCMakeLists.txt text eol=lf[m
[32m+[m[32m*.cmake text eol=lf[m
[32m+[m[32mMakefile text eol=lf[m
[32m+[m
[32m+[m[32m# Scripts.[m
[32m+[m[32m*.sh text eol=lf[m
[32m+[m[32m*.py text eol=lf[m
[32m+[m
[32m+[m[32m# Documentation.[m
[32m+[m[32m*.md text eol=lf[m
[32m+[m[32m*.txt text eol=lf[m
[32m+[m[32m*.mmd text eol=lf[m
[32m+[m
[32m+[m[32m# Configuration files.[m
[32m+[m[32m*.json text eol=lf[m
[32m+[m[32m*.yaml text eol=lf[m
[32m+[m[32m*.yml text eol=lf[m
[32m+[m[32m*.conf text eol=lf[m
[32m+[m[32m*.ini text eol=lf[m
[32m+[m[32m*.service text eol=lf[m
[32m+[m
[32m+[m[32m# Repository configuration.[m
[32m+[m[32m.gitignore text eol=lf[m
[32m+[m[32m.gitattributes text eol=lf[m
[32m+[m[32m.editorconfig text eol=lf[m
[32m+[m[32m.clang-format text eol=lf[m
[32m+[m
[32m+[m[32m# Yocto and BitBake files.[m
[32m+[m[32m*.bb text eol=lf[m
[32m+[m[32m*.bbappend text eol=lf[m
[32m+[m[32m*.bbclass text eol=lf[m
[32m+[m[32m*.inc text eol=lf[m
[32m+[m[32m*.patch text eol=lf[m
[32m+[m
[32m+[m[32m# Docker files.[m
[32m+[m[32mDockerfile text eol=lf[m
[32m+[m[32m.dockerignore text eol=lf[m
[32m+[m
[32m+[m[32m# Windows-specific scripts.[m
[32m+[m[32m*.bat text eol=crlf[m
[32m+[m[32m*.cmd text eol=crlf[m
[32m+[m
[32m+[m[32m# Binary files.[m
[32m+[m[32m*.png binary[m
[32m+[m[32m*.jpg binary[m
[32m+[m[32m*.jpeg binary[m
[32m+[m[32m*.gif binary[m
[32m+[m[32m*.webp binary[m
[32m+[m[32m*.ico binary[m
[32m+[m[32m*.pdf binary[m
[32m+[m[32m*.zip binary[m
[32m+[m[32m*.gz binary[m
[32m+[m[32m*.xz binary[m
[32m+[m[32m*.bin binary[m
[32m+[m[32m*.elf binary[m
[32m+[m[32m*.so binary[m
[32m+[m[32m*.a binary[m
[32m+[m[32m*.o binary[m
\ No newline at end of file[m
