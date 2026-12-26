@echo off
setlocal enabledelayedexpansion
cd /d %~dp0

:: --- Unpack Arguments -------------------------------------------------------
for %%a in (%*) do set "%%a=1"
if not "%msvc%"=="1" if not "%clang%"=="1" set msvc=1
if not "%release%"=="1" set debug=1
if "%debug%"=="1"   set "release=0" && echo [debug mode]
if "%release%"=="1" set "debug=0" && echo [release mode]
if "%msvc%"=="1"    set "clang=0" && echo [msvc compile]
if "%clang%"=="1"   set "msvc=0" && echo [clang compile]

:: --- Setup Build Path -------------------------------------------------------
set code=%cd%\code
set libs=%cd%\dependencies
set time=%cd%\ctime
IF NOT EXIST build mkdir build
pushd build

:: --- Compile/Link Definitions -----------------------------------------------
if "%clang%"=="1" (
	:: --- build commands ---
	set compile=clang
	set out=-o
	set linker=--for-linker
	set dll=-shared -Wno-unused-command-line-argument

	:: --- base warnings ---
	set warns=-Wall -Wextra -Werror -Wshadow -Wdouble-promotion -Wconversion
	set warns=!warns! -Wno-sign-conversion -Wno-pointer-sign -Wno-sign-compare -Wno-logical-not-parentheses -Wno-missing-braces
	set warns=!warns! -Wno-initializer-overrides -Wno-missing-field-initializers -Wno-incompatible-pointer-types -Wno-cast-function-type-mismatch

	:: --- unused flags ---
	set warns=!warns! -Wno-unused-local-typedef -Wno-unused-function -Wno-unused-variable
	:: --- Microsoft extensions ---
	set warns=!warns! -Wno-microsoft-enum-forward-reference -Wno-microsoft-string-literal-from-predefined -Wno-microsoft-anon-tag
	:: --- GNU extensions ---
	set warns=!warns! -Wno-gnu-null-pointer-arithmetic

	:: TODO(long): Fix 4coder indentation please
	set warns=!warns! -Wno-misleading-indentation
	:: TODO(long): Fix UB please
	set warns=!warns! -Wno-null-pointer-subtraction

	:: --- compile options ---
	set opts=-fno-exceptions -fno-async-exceptions -fno-rtti -g3 -fms-compatibility -fms-extensions
	set opts=!opts! -march=native
	if "%asan%"=="1" set opts=!opts! -fsanitize=address
	if "%release%"=="1" set opts=!opts! -O2

	:: --- dependencies setup ---
	set opts=!opts! -I%code%
	set links=-incremental:no -lKernel32.lib -lWinmm.lib -lUserenv.lib -lAdvapi32.lib -lUser32.lib -lGdi32.lib -lDwmapi.lib -lws2_32.lib
)

if "%msvc%"=="1" (
	:: --- build commands ---
	set compile=cl
	set out=/Fe
	set linker=/link
	set dll=/LD

	:: --- base warnings ---
	set warns=/W4 /WX /wd4057 /wd4201 /wd4389 /wd4189 /wd4319

	:: --- unused flags ---
	REM set warns=!warns! /wd4100 /wd4101
	:: --- analyze flags ---
	REM set warns=!warns! /analyze /wd28251 /wd28182 /wd6287 /wd6387
	:: --- this might be useful ---
	set warns=!warns! /wd5287 /wd4098

	:: --- compile options ---
	set opts=/FC /GR- /EHa- /nologo /Zi /Zc:preprocessor
	set opts=!opts! /arch:AVX2  & :: MSVC doesn't have an equivalent to -march=native
	if "%asan%"=="1" set opts=!opts! /fsanitize=address /JMC
	if "%release%"=="1" set opts=!opts! /O2

	:: --- dependencies setup ---
	set opts=!opts! /I%code%
	set links=/incremental:no Kernel32.lib Winmm.lib Userenv.lib Advapi32.lib User32.lib Gdi32.lib Dwmapi.lib ws2_32.lib
)

:: --- Build Everything -------------------------------------------------------
%time% -begin hash.ctm

del *.pdb > NUL 2> NUL
del *.exe > NUL 2> NUL
del *.dll > NUL 2> NUL
del *.lib > NUL 2> NUL

%compile% %opts% -DCHAINING=1 -DUSE_PRIME=0 -DTAGGING=0 %warns% %code%\table\hash_new.c %out%hash_ch.exe    %linker% %links%
%compile% %opts% -DCHAINING=1 -DUSE_PRIME=1 -DTAGGING=0 %warns% %code%\table\hash_new.c %out%hash_ch_p.exe  %linker% %links%
%compile% %opts% -DCHAINING=0 -DUSE_PRIME=0 -DTAGGING=0 %warns% %code%\table\hash_new.c %out%hash_oa.exe    %linker% %links%
%compile% %opts% -DCHAINING=0 -DUSE_PRIME=1 -DTAGGING=0 %warns% %code%\table\hash_new.c %out%hash_oa_p.exe  %linker% %links%
%compile% %opts% -DCHAINING=0 -DUSE_PRIME=0 -DTAGGING=1 %warns% %code%\table\hash_new.c %out%hash_oa_s.exe  %linker% %links%
%compile% %opts% -DCHAINING=0 -DUSE_PRIME=1 -DTAGGING=1 %warns% %code%\table\hash_new.c %out%hash_oa_ps.exe %linker% %links%
%compile% %opts% %warns% %code%\chacha\cc8.c %out%cc8.exe %linker% %links%

:: --- Cleanup Build ----------------------------------------------------------
del *.obj > NUL 2> NUL
del *.o   > NUL 2> NUL
del *.ilk > NUL 2> NUL
del *.exp > NUL 2> NUL
del *.xml > NUL 2> NUL

%time% -end hash.ctm
popd
